"""Run an unmodified SQLite vendor binary via the installed app executable picker."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import random
import re
import sqlite3
import struct
import subprocess
import sys
import time
import zipfile

import replay7

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--compare", action="store_true", help="Run the original executable with two seeded databases")
parser.add_argument("--capture-pipe", action="store_true", help="Capture the original child process output through an inherited pipe")
parser.add_argument("--io-control", action="store_true")
parser.add_argument("--changeset", action="store_true", help="Compare persistent changeset files rather than console text")
parser.add_argument("--revision", default="stage13fmt")
parser.add_argument("--console-handles", action="store_true")
parser.add_argument("--sqlite-shell", action="store_true", help="Run the original sqlite3 shell and compare a read-only query")
parser.add_argument("--sqlite-write", action="store_true", help="Commit and roll back transactions with the original SQLite shell")
parser.add_argument("--seed", type=int, help="Reproduce a randomized database case; requires --compare")
parser.add_argument("--startup-exe", type=Path, help="Compare an original executable with no arguments")
parser.add_argument("--startup-text", help="Text expected in both startup results")
parser.add_argument("--startup-exit", type=int, help="Expected exit of a startup probe, default 0")
parser.add_argument("--source-commit", help="Require the ISO manifest to identify this full Git commit")
parser.add_argument("--startup-dialog-button", nargs=2, action="append", default=[],
                    metavar=("TITLE", "BUTTON"), help="Click a visible guest dialog button")
parser.add_argument("--expect-import-refusal", action="store_true",
                    help="Verify guest import rejection without running the binary on Windows")
parser.add_argument("--observe-startup", action="store_true",
                    help="Record a bounded guest startup observation without grading application success")
parser.add_argument("--capture-text", action="append", default=[],
                    help="Capture a guest screenshot when application output contains this text")
parser.add_argument("--observe-image-cleanup", action="store_true",
                    help="Measure retained image pages and capture the screen after process exit")
parser.add_argument("--startup-readback",
                    help="Compare one file written to the guest Documents folder and the host scratch directory")
parser.add_argument("--startup-input", action="append", type=Path, default=[],
                    help="Stage a caller-supplied data file alongside the executable")
parser.add_argument("--startup-arg", action="append", default=[],
                    help="Launch the original executable with this argument through CreateProcessW")
parser.add_argument("--observe-managed-pages", action="store_true",
                    help="Record kernel-managed pages before, during and after a guest startup diagnostic")
parser.add_argument("--observe-window-class",
                    help="Capture up to two screenshots while a new window of this class is visible")
parser.add_argument("--observe-window-interval", type=float, default=0.75,
                    help="Seconds between the two window screenshots")
parser.add_argument("--observe-window-delay", type=float, default=0,
                    help="Seconds from first visibility to the first screenshot")
args = parser.parse_args()
if not re.fullmatch(r"stage13[a-z0-9]*", args.revision):
    parser.error("--revision must be a lowercase stage13 build revision")
guest_only = args.expect_import_refusal or args.observe_startup
startup_modes = sum((bool(args.startup_text), args.expect_import_refusal, args.observe_startup))
if (args.startup_exe and (args.compare or startup_modes != 1)) or (startup_modes and not args.startup_exe):
    parser.error("Choose --startup-exe with exactly one startup mode and without --compare")
if args.startup_text and not args.startup_exe:
    parser.error("--startup-text requires --startup-exe")
if args.startup_exit is not None and not (
    args.startup_exe and args.startup_text and 0 <= args.startup_exit <= 255
):
    parser.error("--startup-exit requires a startup comparison and an exit code from 0 to 255")
if args.startup_dialog_button and not (args.startup_exe and args.startup_text):
    parser.error("--startup-dialog-button requires a Windows and guest startup comparison")
if args.capture_text and (not args.startup_exe or args.expect_import_refusal):
    parser.error("--capture-text requires application startup observation or comparison")
if args.observe_image_cleanup and not (args.observe_startup and args.capture_text):
    parser.error("--observe-image-cleanup requires --observe-startup and --capture-text")
if args.startup_readback and (not args.startup_text or
                              not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_.-]{0,63}", args.startup_readback)):
    parser.error("--startup-readback requires --startup-text and a plain filename")
if args.startup_input and not (args.startup_exe and args.observe_startup):
    parser.error("--startup-input requires a guest startup observation")
if args.startup_arg and (not args.startup_exe or args.expect_import_refusal):
    parser.error("--startup-arg requires application startup observation or comparison")
if args.observe_managed_pages and not args.observe_startup:
    parser.error("--observe-managed-pages requires --observe-startup")
if args.observe_window_class and (not args.observe_startup or args.capture_text):
    parser.error("--observe-window-class requires --observe-startup without --capture-text")
if not 0 < args.observe_window_interval < 11:
    parser.error("--observe-window-interval must be between zero and eleven seconds")
if not (0 <= args.observe_window_delay < 11 and
        args.observe_window_delay + args.observe_window_interval < 11):
    parser.error("The window screenshot delays must fit within the observation")
if args.console_handles and (not args.compare or args.io_control or args.changeset):
    parser.error("--console-handles requires --compare and excludes other controls")
if args.changeset and (not args.compare or args.io_control):
    parser.error("--changeset requires --compare and excludes --io-control")
if args.io_control and not args.capture_pipe:
    parser.error("--io-control requires --capture-pipe")
if args.capture_pipe and not args.compare:
    parser.error("--capture-pipe requires --compare")
if args.seed is not None and not args.compare:
    parser.error("--seed requires --compare")
if args.sqlite_shell and (not args.compare or not args.capture_pipe or args.changeset
                          or args.io_control or args.console_handles):
    parser.error("--sqlite-shell requires --compare --capture-pipe and excludes controls")
if args.sqlite_write and (not args.sqlite_shell or args.seed is None):
    parser.error("--sqlite-write requires --sqlite-shell and an explicit --seed")
vendor_name = args.startup_exe.name if args.startup_exe else "sqlite3.exe" if args.sqlite_shell else "sqldiff.exe"
if guest_only:
    vendor_name = args.startup_exe.with_suffix(".exe").name
revision = args.revision
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7", "EngacerOS-M14" + revision.upper()),
                             ("m14stage7", "m14" + revision)))
sys.meta_path.insert(0, replay7.ReplayLoader())
from window144_native import ROOT, StoppedDisk, c, clone, f, library, t, task, ui
from pe_fingerprint import fingerprint
from m1 import command, pinned_tools


def launcher(work):
    tools = pinned_tools()
    provider = work / "kernel32.def"
    exports = ("CreateProcessW", "WaitForSingleObject", "GetExitCodeProcess", "CloseHandle",
               "GetLastError", "ExitProcess")
    if args.capture_pipe:
        exports += ("CreatePipe", "SetHandleInformation", "ReadFile", "WriteFile", "GetStdHandle")
    if args.io_control:
        exports += ("CreateFileW", "GetCommandLineW", "GetFileType")
    if args.console_handles:
        exports = tuple(dict.fromkeys((*exports, "CreateFileW", "GetFileType", "GetStdHandle", "WriteConsoleW")))
    provider.write_text("LIBRARY kernel32.dll\nEXPORTS\n" + "\n".join(exports) + "\n", encoding="ascii")
    library_path = work / "kernel32.lib"
    command([tools["lld-link"], "/lib", "/machine:x64", "/def:" + str(provider),
             "/out:" + str(library_path)])
    obj = work / "sqldiff-launcher.obj"
    startup_flags = []
    if args.startup_arg:
        executable = "C:\\Program Files\\7-Zip\\" + vendor_name
        command_line = subprocess.list2cmdline([executable, *args.startup_arg])
        if "\0" in command_line or len(command_line.encode("utf-16-le")) >= 2048:
            raise ValueError("The startup command exceeds the launcher text bound")

        def wide_units(value):
            units = value.encode("utf-16-le")
            return ", ".join(str(item[0]) for item in struct.iter_unpack("<H", units)) + ", 0"

        header = work / "startup-arguments.h"
        header.write_text("static const wchar_t executable[] = {" + wide_units(executable) +
                          "};\nstatic wchar_t command[] = {" + wide_units(command_line) + "};\n",
                          encoding="ascii")
        startup_flags = ["-DSTARTUP_ARGUMENTS", "-I", str(work)]
    command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2", "-Wall", "-Wextra", "-Werror",
             "-ffreestanding", "-fno-builtin", "-fno-stack-protector", "-mno-stack-arg-probe",
             *(["-DSQLITE_WRITE"] if args.sqlite_write else ["-DSQLITE_SHELL"] if args.sqlite_shell else []),
             *(["-DCAPTURE_PIPE"] if args.capture_pipe else []),
             *(["-DIO_CONTROL"] if args.io_control else []),
             *(["-DCHANGESET"] if args.changeset else []),
             *(["-DCONSOLE_CONTROL"] if args.console_handles else []),
             *startup_flags,
             "-c", ROOT / "tests/m14/original_sqldiff_launcher.c", "-o", obj])
    exe = work / "sqldiff-launcher.exe"
    command([tools["lld-link"], "/nodefaultlib", "/timestamp:0", "/subsystem:console", "/manifest:no",
             "/entry:entry", "/dynamicbase", "/fixed:no", "/out:" + str(exe), obj, library_path])
    return exe.read_bytes()


def seed_databases(work, seed):
    rng = random.Random(1413 if seed is None else seed)
    source = {i: rng.getrandbits(64).to_bytes(8, "big").hex() for i in range(1, 65)}
    target = source.copy()
    for i in rng.sample(list(source), 7):
        del target[i]
    for i in rng.sample(list(target), 9) + list(range(65, 72)):
        target[i] = rng.getrandbits(64).to_bytes(8, "big").hex()
    if seed is not None:
        for index, text in zip(range(65, 72), ("", "'", "O'Brien", ",;--", " a ", "x" * 317, '"quoted"')):
            target[index] = text
    for name, rows in (("before.db", source), ("after.db", target)):
        with sqlite3.connect(work / name) as database:
            database.execute("CREATE TABLE sample(id INTEGER PRIMARY KEY, value TEXT NOT NULL)")
            database.executemany("INSERT INTO sample VALUES (?, ?)", rows.items())


def main():
    stage = ROOT / "build/m14-native" / revision
    report_name = "original-sqldiff-audit.json"
    if args.compare:
        report_name = "original-sqldiff-pipe.json" if args.capture_pipe else "original-sqldiff-compare.json"
    if args.changeset:
        report_name = "original-sqldiff-changeset.json"
    elif args.io_control:
        report_name = "original-sqldiff-io-control.json"
    if args.console_handles:
        report_name = "original-sqldiff-console-handles.json"
    if args.sqlite_shell:
        report_name = "original-sqlite-shell.json"
    if args.sqlite_write:
        report_name = "original-sqlite-write.json"
    if args.startup_exe:
        suffix = "observation" if args.observe_startup else "startup"
        if args.startup_arg:
            suffix += "-args"
        if args.observe_window_class:
            suffix += "-window"
            if args.observe_window_delay:
                suffix += "-delayed"
        report_name = f"original-{args.startup_exe.stem}-{suffix}.json"
    manifest = json.loads(ui.manifest_path12().read_bytes())
    if args.source_commit and manifest.get("source_commit") != args.source_commit:
        raise RuntimeError(f"Expected media for {args.source_commit}, "
                           f"found {manifest.get('source_commit')}")
    (stage / report_name).unlink(missing_ok=True)
    vendor = Path(os.environ["LOCALAPPDATA"]) / "EngacerOS/Audits/sqlite-3540100"
    zip_path = vendor / "sqlite-tools-win-x64-3540100.zip"
    pin = "e171f3993a992edf076746926dd52b5e2ebfabaee38818e74987e1d8112ab987"
    if args.startup_exe:
        vendor = args.startup_exe.resolve(strict=True).parent
        pin = None
        original = args.startup_exe.read_bytes()
    else:
        if hashlib.sha3_256(zip_path.read_bytes()).hexdigest() != pin:
            raise RuntimeError("The vendor archive fails its published hash")
        with zipfile.ZipFile(zip_path) as archive:
            original = archive.read(vendor_name)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    iso_name = ui.IMAGE12 + ".iso"
    if (not baseline["passed"] or baseline["build_id"] != manifest["build_id"]
            or baseline["iso_sha256"] != manifest["artifacts"][iso_name]["sha256"]
            or baseline["iso_sha256"] != ui.q.digest(ROOT / "dist" / iso_name)):
        raise RuntimeError("The installed baseline does not belong to the verified ISO")
    source = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{revision}-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, source, "original-sqldiff-audit")
    executable = work / vendor_name
    executable.write_bytes(original)
    reference = work
    if args.compare:
        seed_databases(reference, args.seed)
    inputs = ("before.db", "after.db") if args.compare else ()
    windows_options = ("--changeset", "expected.changeset") if args.changeset else ()
    windows_args = ("-batch", "-readonly", "after.db", "SELECT id,hex(value) FROM sample ORDER BY id;") if args.sqlite_shell else (*windows_options, *inputs, *args.startup_arg)
    if args.sqlite_write:
        (reference / "windows.db").write_bytes((reference / "after.db").read_bytes())
        windows_args = ("-batch", "-bail", "windows.db",
                        "BEGIN; DELETE FROM sample WHERE id=65; ROLLBACK; "
                        "BEGIN; UPDATE sample SET value=value||'!' WHERE id=67; "
                        "INSERT INTO sample VALUES(100, 'persisted'); COMMIT; "
                        "SELECT id,hex(value) FROM sample ORDER BY id;")
    windows = None
    expected = args.startup_text or "two database arguments required"
    if not guest_only:
        windows = subprocess.run([executable, *windows_args], cwd=reference if args.compare or args.startup_readback else vendor,
                                 capture_output=True, text=True, timeout=15)
        if args.compare:
            reference_data = (reference / "expected.changeset").read_bytes() if args.changeset else windows.stdout
            if windows.returncode or not reference_data:
                raise AssertionError((windows.returncode, windows.stdout, windows.stderr))
        elif windows.returncode != ((args.startup_exit or 0) if args.startup_exe else 1) or expected not in windows.stderr + windows.stdout:
            raise AssertionError((windows.returncode, windows.stdout, windows.stderr))

    product = "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"
    path = product + "/" + vendor_name
    launch_path = product + "/sqldiff-launcher.exe" if args.compare or args.startup_arg else path
    payloads = {name: (reference / name).read_bytes() for name in inputs}
    startup_inputs = {}
    reserved_names = {vendor_name.casefold(), "sqldiff-launcher.exe"}
    for input_path in args.startup_input:
        name = input_path.name
        if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_.-]{0,63}", name) or name.casefold() in reserved_names:
            raise ValueError(f"Invalid or duplicate startup input filename: {name}")
        reserved_names.add(name.casefold())
        payloads[name] = input_path.read_bytes()
        startup_inputs[name] = hashlib.sha256(payloads[name]).hexdigest()
    if args.compare or args.startup_arg:
        payloads["sqldiff-launcher.exe"] = launcher(work)

    def boot(label):
        guest = ui.guest(work / label, disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(guest)
        return guest

    def desktop(guest):
        if "M7_DESKTOP_READY build=" + baseline["build_id"] not in guest.log():
            raise RuntimeError("The guest did not boot the verified baseline build")
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "windows apps", 19)
        return pointer

    write_path = "/Users/Owner/Documents/audit-write.db"
    with boot("prepare-installed-shell") as guest:
        pointer = desktop(guest)
        pointer.desktop(12001, True)
        task(guest, pointer, 12003)

    volume = StoppedDisk(disk, library())
    try:
        volume.put(path, original)
        if args.sqlite_write:
            volume.put(write_path, payloads["after.db"])
        for name, data in payloads.items():
            volume.put(product + "/" + name, data)
    finally:
        volume.close()
    if ui.s.s.document(disk, path, 8 * 1024 * 1024) != original:
        raise AssertionError("Native volume bytes differ from the vendor executable")

    booted = boot("original-x64-binary")
    with booted as guest:
        pointer = desktop(guest)
        def select_executable():
            pointer.desktop(12208, True)
            pointer.desktop(12200, True)
            pointer.desktop(12301, True)
            index = f.entries(guest)[launch_path]["index"]
            for _ in range(128):
                if any(row[5] == 55000 + index for row in f.controls(guest)):
                    break
                pointer.desktop(54023, True)
            else:
                raise AssertionError("The original vendor binary was missing from the picker")
            pointer.desktop(55000 + index, True)

        select_executable()
        dialog_actions = []
        if args.startup_dialog_button:
            from original_window_trace4 import views
            scale = c.flag(guest, "scale73") / 2
        observed_windows = {}
        captures = []
        image_cleanup = None
        managed_pages = None
        if args.observe_managed_pages:
            entry_table_address = ui.symbol("entry_pt", 8, installed=True)[0]
            entry_table = struct.unpack("<Q", ui.memory(guest, entry_table_address, 8))[0]
            # TRAP8 = KERNEL_STACK + 0x80000 in the x64 process entry path.
            transition_slot = ((0xFFFF800000001000 + 0x80000) >> 12) & 511

            def transition_slots():
                return list(struct.unpack("<4Q", ui.memory(guest, entry_table + 8 * transition_slot, 32)))

            managed_pages = {"before_launch": f.stats(guest)[0], "peak_during_run": 0,
                             "transition_entries_before": transition_slots()}
        if args.observe_image_cleanup:
            pages_address = ui.symbol("ui_image_pages148", installed=True)[0]
            def image_pages():
                return struct.unpack("<I", ui.memory(guest, pages_address, 4))[0]
            image_cleanup = {"before_launch": image_pages(), "at_captures": []}
        if args.capture_text or args.observe_window_class:
            suffix = "-captures-delayed" if args.observe_window_delay else "-captures"
            capture_dir = stage / f"{args.startup_exe.stem}{suffix}"
            capture_dir.mkdir(exist_ok=True)
        if args.capture_text:
            output_address = ui.symbol("info8", installed=True)[0] + 496
        if args.observe_startup:
            from original_window_trace4 import views
            existing_windows = {window["handle"] for window in views(guest)}
        first_window_seen = None
        next_window_capture = 0.0
        marker = len(guest.log())
        pointer.desktop(54011, True, settle=False)
        deadline = time.monotonic() + (12 if args.observe_startup else 120)
        finished = False
        while time.monotonic() < deadline:
            log = guest.log()[marker:]
            if len(captures) < len(args.capture_text):
                capture_marker = args.capture_text[len(captures)]
                text = ui.memory(guest, output_address, 16384).split(b"\0", 1)[0].decode(errors="replace")
                if capture_marker in text:
                    name = f"frame-{len(captures)+1}"
                    ui.raw_shot(guest, capture_dir, name, True)
                    png = capture_dir / f"{name}.png"
                    captures.append({"text": capture_marker, "file": png.relative_to(stage).as_posix(),
                                     "sha256": hashlib.sha256(png.read_bytes()).hexdigest()})
                    if image_cleanup is not None:
                        image_cleanup["at_captures"].append(image_pages())
            if args.observe_startup:
                for window in views(guest):
                    if window["handle"] not in existing_windows and window["visible"]:
                        observed_windows[window["handle"]] = window
                        now = time.monotonic()
                        if args.observe_window_class == window["class_name"] and first_window_seen is None:
                            first_window_seen = now
                            next_window_capture = now + args.observe_window_delay
                        if (args.observe_window_class == window["class_name"] and len(captures) < 2
                                and now >= next_window_capture):
                            name = f"observe-{len(captures)+1}"
                            ui.raw_shot(guest, capture_dir, name, True)
                            png = capture_dir / f"{name}.png"
                            captures.append({"window": window, "file": png.relative_to(stage).as_posix(),
                                             "sha256": hashlib.sha256(png.read_bytes()).hexdigest(),
                                             "seconds_since_window_seen": round(now - first_window_seen, 3)})
                            next_window_capture = time.monotonic() + args.observe_window_interval
            if managed_pages is not None:
                managed_pages["peak_during_run"] = max(managed_pages["peak_during_run"], f.stats(guest)[0])
            if "M8_JOB_DONE" in log or "M8_JOB_FAILED" in log:
                finished = True
                break
            if len(dialog_actions) < len(args.startup_dialog_button):
                title, label = args.startup_dialog_button[len(dialog_actions)]
                guest_windows = views(guest)
                dialog = next((w for w in guest_windows if w["class_name"] == "#32770"
                               and w["visible"] and w["title"] == title), None)
                if dialog:
                    button = next((w for w in guest_windows if w["parent"] == dialog["handle"]
                                   and w["visible"] and w["enabled"]
                                   and w["class_name"] == "Button" and w["title"] == label), None)
                    if button:
                        x, y = dialog["bounds"][:2]
                        bx, by, width, height = button["bounds"]
                        pointer.move(int((x + 1 + bx + width // 2) * scale),
                                     int((y + 40 + by + height // 2) * scale))
                        pointer.down(True)
                        pointer.down(False)
                        dialog_actions.append({"title": title, "button": label})
            time.sleep(0.1)
        if not finished and not args.observe_startup:
            raise TimeoutError("The native original binary attempt did not finish")
        pointer.drain()
        if managed_pages is not None and finished:
            managed_pages["after_exit"] = f.stats(guest)[0]
            managed_pages["transition_entries_after"] = transition_slots()
        if image_cleanup is not None and finished:
            image_cleanup["after_exit"] = image_pages()
            ui.raw_shot(guest, capture_dir, "after-exit", True)
            png = capture_dir / "after-exit.png"
            image_cleanup["capture"] = {"file": png.relative_to(stage).as_posix(),
                                        "sha256": hashlib.sha256(png.read_bytes()).hexdigest()}
        raw = ui.memory(guest, ui.symbol("info8", installed=True)[0], 496 + 16384)
        state, _, exit_code = struct.unpack_from("<III", raw)
        output = raw[496:].split(b"\0", 1)[0].decode(errors="replace")
        message = raw[304:496].split(b"\0", 1)[0].decode(errors="replace")
        if managed_pages is not None and finished and state == 2 and exit_code == 0:
            select_executable()
            repeat = {"before_launch": f.stats(guest)[0]}
            repeat_marker = len(guest.log())
            pointer.desktop(54011, True, settle=False)
            guest.wait("M8_CPL3_CREATED", repeat_marker)
            guest.wait("M8_JOB_DONE", repeat_marker)
            pointer.drain()
            repeat["after_exit"] = f.stats(guest)[0]
            repeat["transition_entries_after"] = transition_slots()
            managed_pages["repeat"] = repeat
    pe_header = struct.unpack_from("<I", original, 60)[0]
    mapped_size = struct.unpack_from("<I", original, pe_header + 24 + 56)[0]
    original_marker = (f"Mapped PE image: {vendor_name} bytes={mapped_size} "
                       f"source-fnv32={fingerprint(original)}")
    _, mapped, original_output = output.replace("Mapped original image: ", "Mapped PE image: ").partition(original_marker)
    observed_original = bool(mapped)
    observed_original = observed_original and "M8_CPL3_CREATED" in log
    scope = "Ordinary product picker, original x64 executable with no arguments"
    if args.compare:
        scope = "Original x64 sqldiff with independent database inputs"
    elif args.startup_exe:
        scope = "Windows and Engacer result comparison of a caller-supplied x64 executable"
    result = dict(build_id=manifest["build_id"], source_commit=manifest.get("source_commit"),
                  iso_sha256=baseline["iso_sha256"],
                  executable=vendor_name, dataset_seed=args.seed, archive_sha3_256=pin, original_sha256=hashlib.sha256(original).hexdigest(),
                  scope=scope,
                  original_file_bytes=len(original), pe_mapped_bytes=mapped_size,
                  windows_exit=windows.returncode if windows is not None else None,
                  windows_output=(windows.stdout + windows.stderr).replace(str(executable), vendor_name) if windows is not None else None,
                  observed_original=observed_original, native_state=state, native_exit=exit_code, native_message=message,
                  native_output=output, trace=log.splitlines(),
                  matched_missing_arguments=windows is not None and exit_code == windows.returncode and expected in output)
    if args.observe_startup:
        result.pop("matched_missing_arguments")
        result.update(scope="Guest-only startup diagnostic; no application qualification",
                      source_filename=args.startup_exe.name, passed=None,
                      finished_during_observation=finished,
                      entry_dispatch_observed="Windows executable in a protected process." in original_output,
                      unsupported_imports=[line for line in output.splitlines() if line.startswith("Unsupported import: ")],
                      observed_windows=list(observed_windows.values()))
        if image_cleanup is not None:
            result["image_cleanup"] = image_cleanup
        if managed_pages is not None:
            result["managed_pages"] = managed_pages
    elif args.expect_import_refusal:
        result.pop("matched_missing_arguments")
        result.update(scope="Guest-only import refusal of a byte-identical Windows executable",
                      source_filename=args.startup_exe.name, passed=False,
                      observed_import_refusal=observed_original and state == 3 and exit_code != 0 and
                      "M8_JOB_FAILED" in log and
                      "Windows executable in a protected process." not in output and
                      any(line.startswith("Unsupported import: ") for line in output.splitlines()))
    elif args.sqlite_shell:
        result.pop("matched_missing_arguments")
        with sqlite3.connect(reference / "after.db") as target:
            rows = target.execute("SELECT id,value FROM sample ORDER BY id").fetchall()
        if args.sqlite_write:
            rows = [(key, value + "!" if key == 67 else value) for key, value in rows]
            rows.append((100, "persisted"))
        expected_rows = [f"{key}|{value.encode('utf-8').hex().upper()}" for key, value in rows]
        observed_rows = [line for line in output.splitlines() if re.fullmatch(r"[0-9]+\|[0-9A-F]*", line)]
        result.update(scope="Original x64 SQLite shell read-only query over a seeded database",
                      expected_rows=len(expected_rows), observed_rows=len(observed_rows),
                      matched_windows=observed_rows == windows.stdout.splitlines(),
                      matched_independent_rows=observed_rows == expected_rows)
        result["passed"] = (observed_original and exit_code == 0
                            and result["matched_windows"] and result["matched_independent_rows"])
        if args.sqlite_write:
            data = ui.s.s.document(disk, write_path, 16 * 1024 * 1024)
            (work / "readback.db").write_bytes(data)
            with sqlite3.connect(work / "readback.db") as stored:
                integrity = stored.execute("PRAGMA integrity_check").fetchone()[0]
                persisted = stored.execute("SELECT id,value FROM sample ORDER BY id").fetchall()
            result.update(scope="Original x64 SQLite shell commit and rollback with stopped-disk readback",
                          database_sha256=hashlib.sha256(data).hexdigest(),
                          original_database_sha256=hashlib.sha256(payloads["after.db"]).hexdigest(),
                          disk_integrity=integrity, disk_rows_match=persisted == rows,
                          rollback_row_preserved=(65, "") in persisted)
            result["passed"] = result["passed"] and integrity == "ok" and persisted == rows
    elif args.changeset:
        result.pop("matched_missing_arguments")
        try:
            actual = ui.s.s.document(disk, "/Users/Owner/Documents/actual.changeset")
        except AssertionError as error:
            if "Expected persistent file not found" not in str(error):
                raise
            actual = b""
        result.update(native_changeset_bytes=len(actual), windows_changeset_bytes=len(reference_data),
                      native_changeset_sha256=hashlib.sha256(actual).hexdigest(),
                      windows_changeset_sha256=hashlib.sha256(reference_data).hexdigest(),
                      fixture_hashes={name: hashlib.sha256(data).hexdigest() for name, data in payloads.items()},
                      passed=observed_original and exit_code == 0 and actual == reference_data)
    elif args.io_control:
        def fnv(data):
            value = 2166136261
            for byte in data:
                value = ((value ^ byte) * 16777619) & 0xffffffff
            return f"{value:08x}"

        expected_hashes = [fnv(payloads[name]) for name in inputs]
        observed_hashes = re.findall(r"^SQLDIFF_IO ([0-9a-f]{8})$", output, re.M)
        result.update(io_control=True, expected_hashes=expected_hashes, observed_hashes=observed_hashes,
                      passed=exit_code == 0 and expected_hashes == observed_hashes)
    else:
        if args.compare:
            result.pop("matched_missing_arguments")
            sql = "\n".join(line for line in output.splitlines() if re.match(r"^(INSERT|DELETE|UPDATE) ", line))
            result["capture_pipe"] = args.capture_pipe
            result["matches_windows_sql"] = sql == windows.stdout.strip()
            result["fixture_hashes"] = {name: hashlib.sha256(data).hexdigest() for name, data in payloads.items()}
            result["sql_lines"] = len(sql.splitlines())
            result["verified_replay"] = False
            if result["matches_windows_sql"]:
                with sqlite3.connect(":memory:") as parsed:
                    disk = sqlite3.connect(reference / "before.db")
                    try:
                        disk.backup(parsed)
                    finally:
                        disk.close()
                    parsed.executescript(sql)
                    with sqlite3.connect(reference / "after.db") as target:
                        result["verified_replay"] = (parsed.execute("SELECT * FROM sample ORDER BY id").fetchall()
                                                     == target.execute("SELECT * FROM sample ORDER BY id").fetchall())
        result["passed"] = observed_original and (
            exit_code == 0 and result["verified_replay"] if args.compare else result["matched_missing_arguments"])
    if args.console_handles:
        result["console_handle_control"] = all(marker in output.splitlines()
                                               for marker in ("CONOUT_FIRST", "CONOUT_SECOND"))
        result["passed"] = result["passed"] and result["console_handle_control"]
    if args.startup_dialog_button:
        result["dialog_actions"] = dialog_actions
        result["passed"] = result["passed"] and len(dialog_actions) == len(args.startup_dialog_button)
    if startup_inputs:
        result["startup_input_sha256"] = startup_inputs
    if args.startup_arg:
        result["startup_arguments"] = args.startup_arg
        result["launcher_sha256"] = hashlib.sha256(payloads["sqldiff-launcher.exe"]).hexdigest()
    if args.capture_text:
        result["captures"] = captures
        if len(captures) != len(args.capture_text):
            result["capture_incomplete"] = True
            if not args.observe_startup:
                result["passed"] = False
    elif args.observe_window_class:
        result["captures"] = captures
    if args.startup_readback and result["passed"]:
        expected_file = (reference / args.startup_readback).read_bytes()
        actual_file = ui.s.s.document(disk, "/Users/Owner/Documents/" + args.startup_readback)
        result["startup_readback"] = dict(
            filename=args.startup_readback, bytes=len(actual_file),
            windows_sha256=hashlib.sha256(expected_file).hexdigest(),
            guest_sha256=hashlib.sha256(actual_file).hexdigest(),
            matched=actual_file == expected_file)
        result["passed"] = result["startup_readback"]["matched"]
    if args.startup_exe and not guest_only:
        result["matched_startup_result"] = result.pop("matched_missing_arguments")
    data = json.dumps(result, indent=2)
    (stage / report_name).write_text(data + "\n", encoding="utf-8")
    print(data)
    if args.observe_startup:
        return
    if not (result.get("observed_import_refusal") if args.expect_import_refusal else result["passed"]):
        raise AssertionError(f"Native application result disagreed with the reference. See {report_name}.")


if __name__ == "__main__":
    main()
