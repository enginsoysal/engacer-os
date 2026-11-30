"""Capture native M14.11 invalid image and archive states tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui
from inspect_native2 import StoppedDisk, library


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-media-errors-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-media-errors")
    volume = StoppedDisk(disk, library())
    try:
        volume.put("/Users/Owner/Pictures/Damaged.bmp", b"This is not a BMP.")
        volume.put("/Users/Owner/Downloads/Damaged.zip", b"This is not a ZIP.")
    finally:
        volume.close()
    captures = {}
    report = dict(build_id=baseline["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=proof["source_sha256"], captures=captures)
    with ui.guest(work / "desktop", disk, media="installed", ready="M7_DESKTOP_READY",
                  resolution=(1920, 1080), ram=512) as guest:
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


        def select(path):
            row = t.f.entries(guest)[path]["index"]
            for _ in range(128):
                if any(control[5] == 55000 + row for control in t.f.controls(guest)):
                    pointer.desktop(55000 + row, True)
                    c.key(guest, "ret")
                    return
                pointer.desktop(54023, True)
            raise AssertionError(path)

        t.launch(guest, pointer, "image viewer", 14)
        pointer.desktop(10502, True)
        pointer.desktop(54018, True)
        select("/Users/Owner/Pictures/Damaged.bmp")
        capture("image-damaged")
        pointer.desktop(54010, True)

        t.close_all(guest, pointer)
        t.launch(guest, pointer, "archive manager", 13)
        pointer.desktop(54000, True)
        pointer.desktop(54017, True)
        select("/Users/Owner/Downloads/ArchiveSample.zip")
        pointer.desktop(14000, True)
        pointer.desktop(54017, True)
        select("/Users/Owner/Downloads/Damaged.zip")
        capture("archive-damaged")


if __name__ == "__main__":
    main()
