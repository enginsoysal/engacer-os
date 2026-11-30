"""Capture native M14.11 USB read-only, I/O and malformed-volume states tasks."""
import hashlib
import json
import os
import sys
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-usb-errors-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-usb-errors")
    sys.path.insert(0, str(ROOT / "tools/build"))
    from media import fat32

    image = fat32([(2, b"HANDBOOKTXT", b"Owned USB sample.")])
    readonly = work / "readonly.img"
    readonly.write_bytes(image)
    malformed = work / "malformed.img"
    malformed.write_bytes(image[:510] + bytes(2) + image[512:])
    broken = work / "io-error.img"
    broken.write_bytes(image)
    paths = (readonly, malformed, broken)
    digests = {path: hashlib.sha256(path.read_bytes()).hexdigest() for path in paths}
    node = {"driver": "raw", "node-name": "readonly", "read-only": True,
            "file": {"driver": "file", "filename": str(readonly)}}
    extra = ["-blockdev", json.dumps(node), "-device", "usb-storage,id=readonly,bus=xhci.0,drive=readonly"]

    captures = {}
    report = dict(build_id=baseline["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=proof["source_sha256"], captures=captures)
    with ui.guest(work / "desktop", disk, media="installed", ready="M7_DESKTOP_READY",
                  resolution=(1920, 1080), ram=512, extra=extra) as guest:
        ui.s.normal_boot(guest)
        assert "M7_DESKTOP_READY build=" + baseline["build_id"] in guest.log()
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)

        def capture(name, action=None):
            if action is not None:
                pointer.desktop(action, True)
            pointer.drain()
            guest.qmp("stop")
            try:
                ui.raw_shot(guest, target, name, True)
            finally:
                guest.qmp("cont")
            path = target / (name + ".png")
            captures[name] = dict(screenshot=path.name, sha256=hashlib.sha256(path.read_bytes()).hexdigest())
            (target / "results.json").write_bytes((json.dumps(report, indent=2) + "\n").encode())
            print(f"Captured {name}", flush=True)



        f = t.f

        def open_drive():
            pointer.desktop(21000, True)
            action = next(row[5] for row in f.current_controls(guest) if 21100 <= row[5] < 21116)
            pointer.desktop(action, True)
            c.key(guest, "ret")

        def attach(name, filename, fault=None):
            data = {"driver": "file", "filename": str(filename)}
            if fault:
                data = {"driver": "blkdebug", "image": data, "inject-error": [fault]}
            guest.qmp("blockdev-add", {"node-name": name, "driver": "raw", "file": data})
            marker = len(guest.log())
            guest.qmp("device_add", {"driver": "usb-storage", "id": name, "bus": "xhci.0", "drive": name})
            guest.wait("M45_USB_MASS_STORAGE_READY", marker)
            pointer.drain()

        def unplug(name):
            guest.qmp("device_del", {"id": name})
            pointer.drain()

        t.launch(guest, pointer, "files", 1)
        pointer.desktop(94, True)
        row = f.item(guest, pointer, "Welcome.txt")
        pointer.desktop(row, True)
        c.key(guest, "shift", "f10")
        f.menu(guest, pointer, 18000 + row - 1000)
        open_drive()
        capture("usb-readonly-export-disabled")
        assert not f.has(guest, 21005)
        pointer.desktop(21006, True)
        guest.wait("M10_USB_SAFE_TO_REMOVE")
        unplug("readonly")

        attach("malformed", malformed)
        open_drive()
        capture("usb-malformed-volume")
        unplug("malformed")

        fault = {"event": "read_aio", "iotype": "read", "errno": 5, "sector": 0, "once": False}
        attach("ioerror", broken, fault)
        capture("usb-unavailable-after-io-error", 21000)
        assert not any(21100 <= row[5] < 21116 for row in f.current_controls(guest))

    assert all(hashlib.sha256(path.read_bytes()).hexdigest() == digests[path] for path in paths)


if __name__ == "__main__":
    main()
