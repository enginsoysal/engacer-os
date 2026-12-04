"""Exercise ordinary keyboard input delivered to a native Windows app on M14.13."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import sys

import replay7

parser = argparse.ArgumentParser(description=__doc__)
mode = parser.add_mutually_exclusive_group()
mode.add_argument("--isolation", action="store_true")
mode.add_argument("--capture", action="store_true")
parser.add_argument("--image-revision", default="stage13status", choices=("stage13status", "stage13input", "stage13capture", "stage13fsctl"))
parser.add_argument("--hotplug", action="store_true")
args = parser.parse_args()
if args.hotplug and not args.isolation:
    parser.error("--hotplug requires --isolation")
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


def main():
    stage = ROOT / "build/m14-native" / REVISION
    out = stage / ("pointer-capture" if args.capture else "keyboard")
    out.mkdir(parents=True, exist_ok=True)
    c.OUT = out
    manifest = json.loads(ui.manifest_path12().read_bytes())
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == manifest["build_id"]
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
        command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2", "-Wall", "-Wextra",
                 "-Werror", "-ffreestanding", "-fno-builtin", "-fno-stack-protector",
                 "-mno-stack-arg-probe", *(["-DTEST_RAW_HOTPLUG"] if args.hotplug else []),
                 "-c", source, "-o", obj])
        command([tools["lld-link"], "/nodefaultlib", "/timestamp:0", "/subsystem:console",
                 "/entry:entry", "/dynamicbase", "/fixed:no", "/out:" + str(fixture), obj,
                 *libraries])

    def boot(name):
        guest = ui.guest(work / name, disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
        if args.hotplug and name == "keyboard":
            guest.args = [value.replace("usb-mouse,bus=xhci.0", "usb-mouse,id=raw-mouse,bus=xhci.0")
                          for value in guest.args]
        ui.s.normal_boot(guest)
        return guest

    def desktop(guest):
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "windows apps", 19)
        return pointer

    with boot("install-product") as guest:
        pointer = desktop(guest)
        pointer.desktop(12001, True)
        task(guest, pointer, 12003)

    product = "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"
    volume = StoppedDisk(disk, library())
    try:
        volume.put(product + "/7zFM.exe", fixture.read_bytes())
        if args.capture:
            volume.put(product + "/CaptureChild1413.exe", fixture.read_bytes())
    finally:
        volume.close()

    with boot("keyboard") as guest:
        pointer = desktop(guest)
        task(guest, pointer, 12005)
        before = f.stats(guest)[0]
        marker = len(guest.log())
        if args.isolation:
            def control_held():
                return (ui.integer(guest, "legacy_modifiers11", True) |
                        ui.integer(guest, "usb_modifiers11", True)) & 1

            guest.qmp("send-key", {"keys": [{"type": "qcode", "data": "ctrl"}], "hold-time": 5000})
            wait_for(guest, control_held)
        pointer.desktop(12100, True, settle=False)
        guest.wait("M8_CPL3_CREATED", marker)
        if args.hotplug:
            wait_for(guest, lambda: "M1413_RAW_INPUT_DEVICE_INFO_PASS" in output(guest))
            guest.qmp("device_del", {"id": "raw-mouse"})
            wait_for(guest, lambda: "M1413_RAW_MOUSE_DISCONNECTED_PASS" in output(guest))
            guest.qmp("device_add", {"driver": "usb-mouse", "id": "raw-mouse-reconnected", "bus": "xhci.0"})
            wait_for(guest, lambda: "M1413_RAW_MOUSE_RECONNECTED_PASS" in output(guest))
        wait_for(guest, lambda: "M146_CHORD_READY" in output(guest) or "M146_CHORD_FAIL" in output(guest))
        if args.isolation:
            assert "M1413_PRIVATE_KEY_QUEUE_PASS" in output(guest), output(guest)
            assert "M1413_RAW_INPUT_DEVICE_INFO_PASS" in output(guest), output(guest)
            if not args.hotplug:
                assert control_held(), "Control was released before the app checked its queue"
            wait_for(guest, lambda: not control_held())
            guest.qmp("input-send-event", {"events": [
                {"type": "rel", "data": {"axis": "x", "value": 3}},
                {"type": "rel", "data": {"axis": "y", "value": -2}},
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
            assert "M1413_CAPTURE_OWNER_PASS" in output(guest), output(guest)
        keys = (
            ("c", "C"), ("h", "H"), ("i", "I"), ("j", "J"),
            ("backspace", "BACKSPACE"), ("tab", "TAB"), ("ret", "ENTER"),
        )
        for key, name in keys:
            c.key(guest, "ctrl", key)
            wait_for(guest, lambda: f"M146_CHORD_{name}\n" in output(guest))
        guest.wait("M8_JOB_DONE", marker)
        pointer.drain()
        assert "M146_CHORD_IDENTITY_PASS" in output(guest)
        if args.isolation:
            assert "M1413_RAW_KEYBOARD_PACKET_PASS" in output(guest), output(guest)
        retained_pages = f.stats(guest)[0] - before
        assert retained_pages == 0
        assert ui.integer(guest, "ui_resident144", True) == 0
        (out / "serial.log").write_text(guest.log()[marker:], encoding="utf-8")
        (out / "caller-output.txt").write_text(output(guest), encoding="utf-8")

    report = dict(passed=True, build_id=manifest["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=hashlib.sha256(fixture.read_bytes()).hexdigest(),
                  control_chords=[name for _, name in keys], retained_pages=retained_pages)
    if args.isolation:
        report["private_queue_while_control_physically_held"] = True
        report["raw_input_keyboard_mouse_and_foreign_handle_rejection"] = True
        report["raw_keyboard_packet_delivered"] = True
        report["raw_mouse_delta"] = [3, -2]
        report["raw_mouse_middle_button_transitions"] = True
        report["raw_mouse_wheel_delta"] = 120
    if args.hotplug:
        report["mouse_reconnected_with_new_handle"] = True
        report["old_handle_rejected_after_unplug_and_reconnect"] = True
        report["keyboard_continued_after_mouse_removal"] = True
    if args.capture:
        report["foreign_process_cannot_release_pointer_capture"] = True
    (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
