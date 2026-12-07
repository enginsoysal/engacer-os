"""Exercise ordinary keyboard input delivered to a native Windows app on M14.13."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import random
import sys

import replay7

parser = argparse.ArgumentParser(description=__doc__)
mode = parser.add_mutually_exclusive_group()
mode.add_argument("--isolation", action="store_true")
mode.add_argument("--capture", action="store_true")
parser.add_argument("--image-revision", default="stage13status")
parser.add_argument("--source-commit", help="Require the ISO manifest to identify this full Git commit")
parser.add_argument("--require-neutral-pe-log", action="store_true")
parser.add_argument("--hotplug", action="store_true")
parser.add_argument("--usb-interface", action="store_true")
parser.add_argument("--usb-serial-seed", type=int, default=1413)
parser.add_argument("--pair", action="store_true", help="Run input checks across two installed AppIds")
parser.add_argument("--motion", type=int, nargs=2, default=(3, -2), metavar=("DX", "DY"))
args = parser.parse_args()
if not re.fullmatch(r"stage13[a-z0-9]*", args.image_revision):
    parser.error("--image-revision must name an M14.13 build")
if any(not -31 <= value <= 31 or value == 0 for value in args.motion):
    parser.error("--motion requires two nonzero displacements in the range -31 to 31")
if args.hotplug and not args.isolation:
    parser.error("--hotplug requires --isolation")
if args.usb_interface and not args.hotplug:
    parser.error("--usb-interface requires --hotplug")
if args.pair and (not args.isolation or args.hotplug):
    parser.error("--pair requires --isolation with the keyboard and mouse attached")
REVISION = args.image_revision
replay7.REPLACEMENTS.extend((
    ("EngacerOS-M14STAGE7", "EngacerOS-M14" + REVISION.upper()),
    ("m14stage7", "m14" + REVISION),
    ("stage6/chords-fixture", REVISION + "/chords-fixture"),
))
sys.meta_path.insert(0, replay7.ReplayLoader())
from chords146_build import build
from m1 import command, pinned_tools
from original_window_trace4 import wait_for
from window144_native import ROOT, StoppedDisk, c, clone, f, library, output, t, task, ui


def require(condition, detail):
    if not condition:
        raise AssertionError(detail)


def main():
    serial_rng = random.Random(args.usb_serial_seed)
    usb_serials = [f"{serial_rng.getrandbits(64):016x}" for _ in range(3)] if args.usb_interface else []
    stage = ROOT / "build/m14-native" / REVISION
    out = stage / ("keyboard-pair" if args.pair else "pointer-capture" if args.capture else "keyboard-hotplug" if args.hotplug else "keyboard")
    (out / "results.json").unlink(missing_ok=True)
    manifest = json.loads(ui.manifest_path12().read_bytes())
    if args.source_commit and manifest.get("source_commit") != args.source_commit:
        raise RuntimeError(f"Expected media for {args.source_commit}, found {manifest.get('source_commit')}")
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    require(baseline["passed"] and baseline["build_id"] == manifest["build_id"], 'baseline["passed"] and baseline["build_id"] == manifest["build_id"]')
    iso_name = ui.IMAGE12 + ".iso"
    require(baseline["iso_sha256"] == manifest["artifacts"][iso_name]["sha256"]
            == ui.q.digest(ROOT / "dist" / iso_name), "The input baseline does not belong to the verified ISO")
    out.mkdir(parents=True, exist_ok=True)
    c.OUT = out
    source = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{REVISION}-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, source, "m1413-keyboard")
    fixture = build()
    if args.isolation or args.capture:
        tools = pinned_tools()
        obj = out / "input1413.obj"
        libdir = fixture.parent
        source = ROOT / ("tests/m14/capture1413_probe.c" if args.capture else "tests/m14/keyboard1413_probe.c")
        fixture = out / "input1413.exe"
        libraries = [libdir / "kernel32.lib", libdir / "user32.lib"]
        if args.isolation:
            definition = out / "user32-rawinput.def"
            imports = out / "user32-rawinput.lib"
            definition.write_text("LIBRARY user32.dll\nEXPORTS\nGetRawInputDeviceList\nGetRawInputDeviceInfoW\nRegisterRawInputDevices\nGetRawInputData\n",
                                  encoding="ascii")
            command([tools["lld-link"], "/lib", "/machine:x64", "/def:" + str(definition),
                     "/out:" + str(imports)])
            libraries.append(imports)
        if args.hotplug:
            definition = out / "kernel32-hotplug.def"
            imports = out / "kernel32-hotplug.lib"
            definition.write_text("LIBRARY kernel32.dll\nEXPORTS\nSleep\n", encoding="ascii")
            command([tools["lld-link"], "/lib", "/machine:x64", "/def:" + str(definition),
                     "/out:" + str(imports)])
            libraries.append(imports)
        if args.capture:
            extra_exports = {
                "kernel32": ("GetLastError", "GetCommandLineW", "CreateProcessW",
                             "WaitForSingleObject", "GetExitCodeProcess", "CloseHandle"),
                "user32": ("SetCapture", "GetCapture", "ReleaseCapture"),
            }
            for dll, names in extra_exports.items():
                definition = out / (dll + "-capture.def")
                library_path = out / (dll + "-capture.lib")
                definition.write_text(f"LIBRARY {dll}.dll\nEXPORTS\n" + "\n".join(names) + "\n",
                                      encoding="ascii")
                command([tools["lld-link"], "/lib", "/machine:x64", "/def:" + str(definition),
                         "/out:" + str(library_path)])
                libraries.append(library_path)
        motion_defines = [f"-DTEST_MOUSE_X={args.motion[0]}", f"-DTEST_MOUSE_Y={args.motion[1]}"] if args.isolation else []
        usb_defines = [f"-DTEST_USB_SERIAL_{i}=0x{value}ULL" for i, value in enumerate(usb_serials)]
        command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2", "-Wall", "-Wextra",
                 "-Werror", "-ffreestanding", "-fno-builtin", "-fno-stack-protector",
                 "-mno-stack-arg-probe", *(["-DTEST_RAW_HOTPLUG"] if args.hotplug else []), *motion_defines,
                 *(["-DTEST_USB_INTERFACE", "-I", ROOT / "include"] if args.usb_interface else []), *usb_defines,
                 "-c", source, "-o", obj])
        command([tools["lld-link"], "/nodefaultlib", "/timestamp:0", "/subsystem:console",
                 "/entry:entry", "/dynamicbase", "/fixed:no", "/out:" + str(fixture), obj,
                 *libraries])

    def boot(name):
        guest = ui.guest(work / name, disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
        if args.hotplug and name == "keyboard":
            guest.args = [value.replace("usb-mouse,bus=xhci.0", "usb-mouse,id=raw-mouse,bus=xhci.0")
                          for value in guest.args]
            if args.usb_interface:
                guest.args = [value.replace("usb-kbd,bus=xhci.0", f"usb-kbd,bus=xhci.0,serial={usb_serials[0]}")
                              .replace("usb-mouse,id=raw-mouse,bus=xhci.0",
                                       f"usb-mouse,id=raw-mouse,bus=xhci.0,serial={usb_serials[1]}")
                              for value in guest.args]
        ui.s.normal_boot(guest)
        return guest

    def desktop(guest):
        guest.wait("M7_DESKTOP_READY build=" + baseline["build_id"])
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "windows apps", 19)
        return pointer

    product = "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"
    second = "/Applications/Windows/{A23B657D-838B-4C9B-8F9D-386E50C1A76B}"

    def picker_select(guest, pointer, path):
        row = f.entries(guest)[path]["index"]
        for _ in range(128):
            if any(control[5] == 55000 + row for control in f.controls(guest)):
                pointer.desktop(55000 + row, True)
                return
            pointer.desktop(54023, True)
        raise AssertionError("Picker path missing: " + path)

    def choose_product(guest, pointer, root):
        pointer.desktop(12208, True)
        entries = f.entries(guest)
        roots = sorted((path for path in (product, second) if path in entries),
                       key=lambda path: entries[path]["index"])
        pointer.desktop(12200 + roots.index(root), True)

    if args.pair:
        package = "npp.8.9.9.1.Installer.x64.msi"
        download = "/Users/Owner/Downloads/" + package
        volume = StoppedDisk(disk, library())
        try:
            source = Path(os.environ["LOCALAPPDATA"]) / "EngacerOS/Research/M14/0" / package
            volume.put(download, source.read_bytes())
        finally:
            volume.close()

    with boot("install-product") as guest:
        pointer = desktop(guest)
        pointer.desktop(12001, True)
        task(guest, pointer, 12003, 600)
        if args.pair:
            pointer.desktop(12013, True)
            require(c.flag(guest, "picker12") == 9, 'c.flag(guest, "picker12") == 9')
            pointer.desktop(54019, True)
            c.key(guest, "ctrl", "a")
            c.type_text(guest, "/Users/Owner/Downloads")
            c.key(guest, "ret")
            pointer.drain()
            picker_select(guest, pointer, download)
            pointer.desktop(54011, True)
            task(guest, pointer, 12000)
            pointer.desktop(12001, True)
            task(guest, pointer, 12003, 600)
            require(second + "/product.bin" in f.entries(guest), 'second + "/product.bin" in f.entries(guest)')

    volume = StoppedDisk(disk, library())
    try:
        if args.pair:
            for root in (product, second):
                volume.put(root + "/Input1413.exe", fixture.read_bytes())
        else:
            volume.put(product + "/7zFM.exe", fixture.read_bytes())
        if args.capture:
            volume.put(product + "/CaptureChild1413.exe", fixture.read_bytes())
    finally:
        volume.close()

    def transition_stack_pages(guest):
        address, size = ui.symbol("entry_pt", installed=True)
        page_table = int.from_bytes(ui.memory(guest, address, size), "little")
        # Observe the permanent Windows entry stack at TRAP8.
        first_entry = (0xffff800000081000 >> 12) & 511
        entries = ui.memory(guest, page_table + first_entry * 8, 32)
        return sum(bool(entries[offset] & 1) for offset in range(0, 32, 8))

    phases = {}

    def exercise(guest, pointer, label, root=None):
        control = 12100
        if root:
            choose_product(guest, pointer, root)
            pointer.desktop(12301, True)
            picker_select(guest, pointer, root + "/Input1413.exe")
            control = 54011
        else:
            task(guest, pointer, 12005)
        before = f.stats(guest)[0]
        transition_before = transition_stack_pages(guest) if root else 0
        marker = len(guest.log())
        if args.isolation:
            def control_held():
                return (ui.integer(guest, "legacy_modifiers11", True) |
                        ui.integer(guest, "usb_modifiers11", True)) & 1

            guest.qmp("send-key", {"keys": [{"type": "qcode", "data": "ctrl"}], "hold-time": 5000})
            wait_for(guest, control_held)
        pointer.desktop(control, True, settle=False)
        guest.wait("M8_CPL3_CREATED", marker)
        if args.hotplug:
            wait_for(guest, lambda: "M1413_RAW_INPUT_DEVICE_INFO_PASS" in output(guest))
            guest.qmp("device_del", {"id": "raw-mouse"})
            wait_for(guest, lambda: "M1413_RAW_MOUSE_DISCONNECTED_PASS" in output(guest))
            replacement = {"driver": "usb-mouse", "id": "raw-mouse-reconnected", "bus": "xhci.0"}
            if args.usb_interface:
                replacement["serial"] = usb_serials[2]
            guest.qmp("device_add", replacement)
            wait_for(guest, lambda: "M1413_RAW_MOUSE_RECONNECTED_PASS" in output(guest))
        wait_for(guest, lambda: "M146_CHORD_READY" in output(guest) or "M146_CHORD_FAIL" in output(guest))
        if args.isolation:
            require("M1413_PRIVATE_KEY_QUEUE_PASS" in output(guest), output(guest))
            require("M1413_RAW_INPUT_DEVICE_INFO_PASS" in output(guest), output(guest))
            if not args.hotplug:
                require(control_held(), "Control was released before the app checked its queue")
            wait_for(guest, lambda: not control_held())
            guest.qmp("input-send-event", {"events": [
                {"type": "rel", "data": {"axis": "x", "value": args.motion[0]}},
                {"type": "rel", "data": {"axis": "y", "value": args.motion[1]}},
            ]})
            wait_for(guest, lambda: "M1413_RAW_MOUSE_PACKET_PASS" in output(guest))
            for down, marker_name in ((True, "DOWN"), (False, "UP")):
                guest.qmp("input-send-event", {"events": [
                    {"type": "btn", "data": {"button": "middle", "down": down}},
                ]})
                wait_for(guest, lambda: f"M1413_RAW_MOUSE_MIDDLE_{marker_name}" in output(guest))
            guest.qmp("input-send-event", {"events": [
                {"type": "btn", "data": {"button": "wheel-up", "down": True}},
                {"type": "btn", "data": {"button": "wheel-up", "down": False}},
            ]})
            wait_for(guest, lambda: "M1413_RAW_MOUSE_WHEEL_PASS" in output(guest))
        if args.capture:
            require("M1413_CAPTURE_OWNER_PASS" in output(guest), output(guest))
        keys = (
            ("c", "C"), ("h", "H"), ("i", "I"), ("j", "J"),
            ("backspace", "BACKSPACE"), ("tab", "TAB"), ("ret", "ENTER"),
        )
        for key, name in keys:
            c.key(guest, "ctrl", key)
            wait_for(guest, lambda: f"M146_CHORD_{name}\n" in output(guest))
        guest.wait("M8_JOB_DONE", marker)
        pointer.drain()
        require("M146_CHORD_IDENTITY_PASS" in output(guest), '"M146_CHORD_IDENTITY_PASS" in output(guest)')
        if args.isolation:
            require("M1413_RAW_KEYBOARD_PACKET_PASS" in output(guest), output(guest))
        retained_pages = f.stats(guest)[0] - before
        if root:
            transition_after = transition_stack_pages(guest)
            require(transition_before in (0, 4) and transition_after == 4, 'transition_before in (0, 4) and transition_after == 4')
            stack_pages = transition_after - transition_before
            retained_pages -= stack_pages
            phases[label.rstrip("-")] = {"windows_transition_stack_pages": stack_pages,
                                         "retained_app_pages": retained_pages}
        require(retained_pages == 0, (label, before, retained_pages))
        require(ui.integer(guest, "ui_resident144", True) == 0, 'ui.integer(guest, "ui_resident144", True) == 0')
        (out / (label + "serial.log")).write_text(guest.log()[marker:], encoding="utf-8")
        caller_output = output(guest)
        (out / (label + "caller-output.txt")).write_text(caller_output, encoding="utf-8")
        if args.usb_interface:
            require("M1413_USB_INTERFACE_DESCRIPTOR_PASS" in caller_output.splitlines() and
                    "M1413_USB_INTERFACE_GENERATION_PASS" in caller_output.splitlines(), caller_output)
        if args.require_neutral_pe_log:
            require(any(line.startswith("Mapped PE image: 7zFM.exe bytes=")
                        for line in caller_output.splitlines()), caller_output)
            require("Running the Windows executable in a protected process." in caller_output, caller_output)
            require("Mapped original image:" not in caller_output and
                    "Running the original Windows executable" not in caller_output, caller_output)
        return [name for _, name in keys], retained_pages

    with boot("keyboard") as guest:
        pointer = desktop(guest)
        keys, retained_pages = exercise(guest, pointer, "app-a-" if args.pair else "",
                                        product if args.pair else None)
        if args.pair:
            exercise(guest, pointer, "app-b-before-", second)
    if args.pair:
        with boot("keyboard-remove") as guest:
            pointer = desktop(guest)
            choose_product(guest, pointer, product)
            pointer.desktop(12002, True)
            task(guest, pointer, 12003, 600)
            entries = f.entries(guest)
            require(product + "/product.bin" not in entries and second + "/product.bin" in entries,
                    "App A must be removed while App B remains installed")
            exercise(guest, pointer, "app-b-after-", second)
        with boot("keyboard-reboot") as guest:
            exercise(guest, desktop(guest), "app-b-reboot-", second)

    report = dict(passed=True, build_id=manifest["build_id"], iso_sha256=baseline["iso_sha256"],
                  source_commit=manifest.get("source_commit"),
                  executable_scope="Purpose-built AMD64 probe in a disposable installed app environment",
                  fixture_sha256=hashlib.sha256(fixture.read_bytes()).hexdigest(),
                  control_chords=keys, retained_pages=retained_pages)
    if args.isolation:
        report["private_queue_while_control_physically_held"] = True
        report["raw_input_keyboard_mouse_and_foreign_handle_rejection"] = True
        report["raw_keyboard_packet_delivered"] = True
        report["raw_mouse_delta"] = list(args.motion)
        report["raw_mouse_middle_button_transitions"] = True
        report["raw_mouse_wheel_delta"] = 120
    if args.hotplug:
        report["mouse_reconnected_with_new_handle"] = True
        report["old_handle_rejected_after_unplug_and_reconnect"] = True
        report["keyboard_continued_after_mouse_removal"] = True
    if args.usb_interface:
        report["usb_serial_seed"] = args.usb_serial_seed
        report["verified_usb_serials"] = dict(zip(("keyboard", "mouse", "replacement"), usb_serials))
    if args.pair:
        report["app_ids"] = {"7-Zip": product.rsplit("/", 1)[1], "Notepad++": second.rsplit("/", 1)[1]}
        report["input_checks_by_phase"] = phases
    if args.capture:
        report["foreign_process_cannot_release_pointer_capture"] = True
    (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
