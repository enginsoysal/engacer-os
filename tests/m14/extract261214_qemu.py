"""Exercise the installed, original 7-Zip GUI with host-generated archives."""
import argparse
import ctypes
from datetime import datetime, timezone
import io
import json
import os
import random
import re
import secrets
import struct
import time
import zipfile
from pathlib import Path
from contextlib import contextmanager

os.environ.setdefault("ENGACER12_IMAGE", "EngacerOS-M14R261214")

from ownership261213_qemu import (
    A, MSI, ROOT, StoppedDisk, checkpoints, desktop, entries, files, front, install_system, library, sha, task, ui,
)
from original_menu145_run import commands
from original_window_trace4 import views, wait_for
from dll261205_qemu import choose_file
from recovery261212_qemu import handoff
from repair261209_qemu import select
from update261210_qemu import mapped_fingerprint
from window144_native import output

DOCS = "/Users/Owner/Documents"
DLL = A + "/7z.dll"
ZIP_DATE = (2026, 12, 14, 0, 0, 0)
ZIP_FILETIME = (int(datetime(*ZIP_DATE, tzinfo=timezone.utc).timestamp()) + 11644473600) * 10_000_000


def click_label(guest, pointer, window_class, label, clicks=1):
    table = {row["handle"]: row for row in views(guest)}
    for view in table.values():
        if view["class_name"] != window_class or not view["visible"]:
            continue
        command = next((row for row in commands(guest, view["handle"]) if row["text"] == label), None)
        if command:
            break
    else:
        raise AssertionError((window_class, label, list(table.values())))
    x, y = command["bounds"][:2]
    node = view
    x += 4 + bool(node["style"] & 0x800000)
    y += 8 + bool(node["style"] & 0x800000)
    while node["parent"]:
        x += node["bounds"][0]
        y += node["bounds"][1]
        node = table[node["parent"]]
        if node["parent"]:
            x += bool(node["style"] & 0x800000)
            y += bool(node["style"] & 0x800000)
        else:
            x += node["bounds"][0] + 1
            y += node["bounds"][1] + 40 + (24 if commands(guest, node["handle"], True) else 0)
    scale = desktop.c.flag(guest, "scale73") / 2
    pointer.move(int(x * scale), int(y * scale))
    for _ in range(clicks):
        pointer.down(True)
        pointer.down(False)
    pointer.drain()


def dialog_button(guest, pointer, dialog, button):
    x, y = dialog["bounds"][:2]
    bx, by, bw, bh = button["bounds"]
    pointer.logical(x + 1 + bx + bw // 2, y + 40 + by + bh // 2, installed=True)
    pointer.drain()



def archive(payloads):
    buffer = io.BytesIO()
    with zipfile.ZipFile(buffer, "w", zipfile.ZIP_DEFLATED) as target:
        for name, body in payloads.items():
            entry = zipfile.ZipInfo(name, ZIP_DATE)
            entry.create_system = 0  # DOS/Windows attributes
            entry.external_attr = 0x20
            target.writestr(entry, body, zipfile.ZIP_DEFLATED)
    return buffer.getvalue()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--seed", type=lambda value: int(value, 0), help="reuse a recorded archive seed")
    parser.add_argument("--resume", nargs=2, type=Path, metavar=("DISK", "RECEIPT"),
                        help="rerun the GUI observations after an interrupted run with untouched outputs")
    args = parser.parse_args()
    prior_run = json.loads(args.resume[1].read_text()) if args.resume else None
    manifest = json.loads(ui.manifest_path12().read_text())
    iso_sha = sha(ui.iso_path12().read_bytes())
    assert iso_sha == manifest["artifacts"][ui.IMAGE12 + ".iso"]["sha256"]
    usb = ROOT / "dist" / (ui.IMAGE12 + "-usb.img")
    usb_sha = sha(usb.read_bytes())
    assert usb_sha == manifest["artifacts"][usb.name]["sha256"]
    out = ROOT / "build/m14-native/2612-14" / ui.IMAGE12
    out.mkdir(parents=True, exist_ok=True)
    work = ui.q.new_work("m2612-14-extract")
    disk = args.resume[0] if args.resume else ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    seed = args.seed if args.seed is not None else secrets.randbits(64)
    run_id = f"{seed:016x}"
    rng = random.Random(seed)
    names = {mode: f"{mode}-{run_id}.zip" for mode in ("good", "corrupt", "missing")}
    payloads = {mode: {f"{mode}-{run_id}-a.txt": rng.randbytes(517),
                       f"{mode}-{run_id}-b.bin": rng.randbytes(1813)} for mode in names}
    report = dict(passed=False, source_commit=manifest["source_commit"], build_id=manifest["build_id"],
                  iso_sha256=iso_sha, usb_sha256=usb_sha, seed=seed, fixture=work.name, archives={}, checks={})
    document = ui.s.s.document
    if prior_run:
        for key in ("source_commit", "build_id", "iso_sha256"):
            assert prior_run[key] == report[key]
        report["fixture"] = prior_run["fixture"]
        for key in ("usb_handoff", "usb_checkpoints"):
            report[key] = prior_run[key]

    @contextmanager
    def boot(phase):
        guest = ui.guest(work / phase, disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(guest)
        try:
            with guest:
                assert "M7_DESKTOP_READY build=" + manifest["build_id"] in guest.log()
                yield guest, ui.Pointer(guest)
        finally:
            (out / (phase + ".log")).write_text(guest.log(), encoding="utf-8")

    def read_outputs(mode):
        leaves = payloads[mode]
        return {path: sha(document(disk, path, 8192)) for path in sorted(entries(disk))
                if path.rsplit("/", 1)[-1] in leaves}

    def read_metadata(paths):
        result = {}
        for path in entries(disk):
            if not (path.startswith("/Data/Windows/") and "/Files/m" in path):
                continue
            raw = document(disk, path, 552)
            assert len(raw) == 552 and raw[:8] == b"M14ENFM1"
            target = raw[264:520].split(b"\0", 1)[0].decode("utf-8")
            if target in paths:
                created, accessed, written, attributes = struct.unpack_from("<3QI", raw, 520)
                result[target] = dict(created=created, accessed=accessed, written=written, attributes=attributes)
        return result

    def gui_extract(phase):
        check = report["checks"][phase] = {}
        with boot(phase) as (guest, pointer):
            try:
                select(guest, pointer, A)
                pointer.desktop(12301, True)
                choose_file(guest, pointer, A + "/7zFM.exe")
                start = len(guest.log())
                pointer.desktop(54011, True, settle=False)
                guest.wait("M8_CPL3_CREATED", start, timeout=30)
                wait_for(guest, lambda: any(row["class_name"] == "7-Zip::FM" and row["visible"]
                                            for row in views(guest)))
                pointer.drain()
                click_label(guest, pointer, "SysListView32", "Documents", 2)
                wait_for(guest, lambda: any(row["text"] == names[phase]
                           for view in views(guest) if view["class_name"] == "SysListView32" and view["visible"]
                           for row in commands(guest, view["handle"])))
                time.sleep(.6)
                click_label(guest, pointer, "SysListView32", names[phase])
                click_label(guest, pointer, "ToolbarWindow32", "Extract")
                modal = wait_for(guest, lambda: next((row for row in views(guest)
                                 if row["class_name"] == "#32770" and row["visible"]), None))
                check["initial_dialog"] = modal
                check["initial_controls"] = views(guest)
                if phase == "missing":
                    message = next((row["title"] for row in check["initial_controls"]
                                    if row["parent"] == modal["handle"]
                                    and "Codec Load Error" in row["title"] and "7z.dll" in row["title"]), None)
                    assert message and "#8007007E" in message, check["initial_controls"]
                    check["error_dialog"] = modal
                    check["loader_error"] = message
                    return
                assert modal["title"].startswith("Extract :") and modal["title"].endswith(names[phase]), modal
                confirm = wait_for(guest, lambda: next((row for row in views(guest)
                                   if row["parent"] == modal["handle"] and row["class_name"] == "Button"
                                   and row["title"] == "OK" and row["enabled"]), None))
                dialog_button(guest, pointer, modal, confirm)
                deadline = time.monotonic() + 90
                while time.monotonic() < deadline:
                    log = guest.log()[start:]
                    exits = re.findall(r"^M142_CHILD_EXIT .+ code=(0x[0-9a-f]+)$", log, re.MULTILINE)
                    if exits:
                        check["child_exit"] = int(exits[-1], 16)
                        break
                    visible = [row for row in views(guest) if row["visible"]]
                    dialogs = [row for row in visible if row["class_name"] == "#32770"]
                    error_dialog = next((row for row in dialogs if any(
                        clue in item["title"].lower()
                        for item in visible if item is row or item["parent"] == row["handle"]
                        for clue in ("error", "messages", "cannot open", "can not open", "cannot load", "can not load", "7z.dll")
                    ) and not row["title"].endswith(".zip") and not row["title"].startswith(("0%", "100%"))), None)
                    if error_dialog:
                        check["error_dialog"] = error_dialog
                        break
                    terminal = next((row for row in dialogs if row["title"].startswith("100%")), None)
                    if terminal:
                        finished = [row for row in views(guest) if row["parent"] == terminal["handle"]
                                    and row["class_name"] == "Button" and row["title"] == "&Close"]
                        if finished:
                            dialog_button(guest, pointer, terminal, finished[0])
                    time.sleep(.25)
                else:
                    check["timed_out"] = True
            finally:
                check["output"] = output(guest)
                check["windows"] = views(guest)
                ui.raw_shot(guest, out, phase, True)

    try:
        if not prior_run:
            target = ui.q.sparse_disk(work / "usb-target.img", 2 * 1024**3)
            usb_guest = ui.guest(work / "usb", target, media="usb", ready="M6_WIZARD_READY", ram=5120)
            usb_guest.args[usb_guest.args.index("-machine")+1] += ",max-ram-below-4g=512M"
            with usb_guest:
                log = usb_guest.log()
                report["usb_handoff"] = handoff(log)
                assert report["usb_handoff"]["image_above_4g"]
                report["usb_checkpoints"] = checkpoints(log, "Opening setup")
            (out / "usb.log").write_text(log, encoding="utf-8")
            install_system(work, disk, out)
            with boot("install-7zip") as (guest, pointer):
                front(guest, pointer)
                desktop.close_all(guest, pointer)
                desktop.launch(guest, pointer, "files", 1)
                files.visit(guest, pointer, "/Users/Owner/Downloads")
                files.double(guest, pointer, files.item(guest, pointer, MSI))
                assert "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" in task(guest, pointer, 12000)
                pointer.desktop(12001, True)
                task(guest, pointer, 12003, timeout=600)
        prior = json.loads((ROOT / "evidence/2612/13/release-acceptance.json").read_text())
        for leaf in ("7zFM.exe", "7zG.exe", "7z.dll"):
            path = A + "/" + leaf
            assert sha(document(disk, path, 8 * 1024**2)) == prior["payload_sha256"][path]
        dll = document(disk, DLL, 8 * 1024**2)
        report["dll_sha256"] = sha(dll)
        report["dll_fingerprint"] = mapped_fingerprint(dll)
        lib = library(["remove"])
        volume = StoppedDisk(disk, lib)
        try:
            for mode, leaf in names.items():
                data = archive(payloads[mode])
                if mode == "corrupt":
                    data = data[:10]
                volume.put(DOCS + "/" + leaf, data)
                report["archives"][mode] = dict(sha256=sha(data),
                                               expected={name: sha(body) for name, body in payloads[mode].items()})
        finally:
            volume.close()
        for phase in names:
            assert not read_outputs(phase)
            if phase == "missing":
                volume = StoppedDisk(disk, lib)
                try:
                    assert lib.v6_remove(ctypes.byref(volume.volume), DLL.encode()) == 0
                finally:
                    volume.close()
                assert DLL not in entries(disk)
            gui_extract(phase)
            check = report["checks"][phase]
            check["actual"] = read_outputs(phase)
            assert sha(document(disk, DOCS + "/" + names[phase], 8192)) == report["archives"][phase]["sha256"]
            if phase == "good":
                assert len(check["actual"]) == len(payloads[phase])
                assert {path.rsplit("/", 1)[-1]: digest for path, digest in check["actual"].items()} == report["archives"][phase]["expected"]
                assert check.get("child_exit") == 0, "Extraction did not exit successfully"
                check["metadata"] = read_metadata(check["actual"])
                assert check["metadata"].keys() == check["actual"].keys()
                assert all(row["written"] == ZIP_FILETIME for row in check["metadata"].values()), check["metadata"]
                trace = check["output"] + "\n" + (out / (phase + ".log")).read_text()
                assert "PE source path: " + DLL in trace
                assert f"source-fnv32={report['dll_fingerprint']}" in trace
            else:
                assert not check["actual"], f"{phase} created output"
                assert check.get("child_exit", 0) != 0 or check.get("error_dialog"), f"{phase} lacked an observed error"
                if phase == "missing":
                    assert "Mapped PE image: 7z.dll " not in check["output"]
        report["passed"] = True
    finally:
        (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
