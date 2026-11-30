"""Capture native M14.11 ZIP extraction, image viewing and screen capture."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-mediafiles-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-mediafiles")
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
                    return
                pointer.desktop(54023, True)
            raise AssertionError(path)

        t.launch(guest, pointer, "image viewer", 14)
        capture("image-choose", 10502)
        pointer.desktop(54018, True)
        select("/Users/Owner/Pictures/ColorStudy.bmp")
        capture("image-selected")
        c.key(guest, "ret")
        capture("image-bmp-opened")
        assert t.f.app(guest)["path"].endswith("/ColorStudy.bmp")

        t.close_all(guest, pointer)
        t.launch(guest, pointer, "archive manager", 13)
        capture("archive-open-picker", 54000)
        pointer.desktop(54017, True)
        select("/Users/Owner/Downloads/ArchiveSample.zip")
        c.key(guest, "ret")
        capture("archive-entries")
        assert t.f.app(guest)["path"].endswith("/ArchiveSample.zip")
        pointer.desktop(54002, True)
        capture("archive-extract-location", 54016)
        capture("archive-extracted", 54011)
        assert any(path.startswith("/Users/Owner/Documents/Extracted")
                   for path in t.f.entries(guest))
        capture("archive-output-folder", 14005)

        t.close_all(guest, pointer)
        t.launch(guest, pointer, "screenshot", 15)
        capture("screenshot-saved", 10500)
        assert any(path.startswith("/Users/Owner/Pictures/Screenshots/") and path.endswith(".bmp")
                   for path in t.f.entries(guest))
        capture("screenshot-open-picture", 10501)


if __name__ == "__main__":
    main()
