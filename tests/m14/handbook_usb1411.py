"""Capture native M14.11 USB attachment, import and safe removal tasks."""
import hashlib
import json
import os
import sys
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-usb-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-usb")
    sys.path.insert(0, str(ROOT / "tools/build"))
    from media import fat32
    sys.path.insert(0, str(ROOT / "tools/local/m10-python"))
    from pyfatfs.PyFatFS import PyFatFS

    payload = b"Engacer OS handbook removable-media sample.\n"
    export_contents = ui.s.s.document(disk, "/Users/Owner/Documents/Welcome.txt")
    usb = work / "owned-usb.img"
    usb.write_bytes(fat32([(2, b"HANDBOOKTXT", payload)]))
    extra = ["-drive", f"if=none,id=handbook-usb,format=raw,file={usb}"]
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


        c.key(guest, "meta_l", "a")
        capture("usb-hardware-inventory", 58014)
        t.close_all(guest, pointer)

        t.launch(guest, pointer, "files", 1)
        capture("usb-before-attach", 21000)
        marker = len(guest.log())
        guest.qmp("device_add", {"driver": "usb-storage", "id": "owned-handbook",
                                 "bus": "xhci.0", "drive": "handbook-usb"})
        guest.wait("M10_USB_WRITABLE", marker, timeout=90)
        capture("usb-after-attach", 21000)
        drive = next(control[5] for control in t.f.current_controls(guest) if 21100 <= control[5] < 21116)
        pointer.desktop(drive, True)
        c.key(guest, "ret")
        capture("usb-mounted-files")
        capture("usb-file-selected", 21201)
        marker = len(guest.log())
        pointer.desktop(21004, True)
        guest.wait("M12_USB_COOPERATIVE_IMPORTED", marker, timeout=90)
        capture("usb-file-copied")
        path = "/Users/Owner/Downloads/HANDBOOK.TXT"
        assert path in t.f.entries(guest)

        pointer.desktop(94, True)
        row = t.f.item(guest, pointer, "Welcome.txt")
        pointer.desktop(row, True)
        c.key(guest, "shift", "f10")
        capture("usb-export-menu")
        t.f.menu(guest, pointer, 18000 + row - 1000)
        capture("usb-export-destination")
        pointer.desktop(drive, True)
        c.key(guest, "ret")
        capture("usb-export-ready")
        marker = len(guest.log())
        pointer.desktop(21005, True)
        guest.wait("M10_USB_FILE_EXPORTED", marker, timeout=90)
        capture("usb-export-completed")

        marker = len(guest.log())
        pointer.desktop(21006, True)
        guest.wait("M10_USB_SAFE_TO_REMOVE", marker, timeout=90)
        capture("usb-safe-to-unplug")
        guest.qmp("device_del", {"id": "owned-handbook"})
        capture("usb-after-removal", 21000)
        capture("usb-copy-in-downloads", 95)

    assert ui.s.s.document(disk, path) == payload
    with PyFatFS(str(usb), read_only=True, preserve_case=True) as fat:
        assert fat.readbytes("/HANDBOOK.TXT") == payload
        assert fat.readbytes("/Welcome.txt") == export_contents


if __name__ == "__main__":
    main()
