"""Capture native M14.11 Text Editor save and rejected-file states tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui
from inspect_native2 import StoppedDisk, library


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-editor-files-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-editor-files")
    volume = StoppedDisk(disk, library())
    try:
        volume.put("/Users/Owner/Documents/Handbook.txt", b"Handbook sample")
        volume.put("/Users/Owner/Documents/Large.txt", b"x" * 8192)
        volume.put("/Users/Owner/Documents/InvalidText.txt", bytes([255, 254, 0]))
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


        def open_file(name):
            pointer.desktop(54000, True)
            pointer.desktop(54016, True)
            select("/Users/Owner/Documents/" + name)

        t.launch(guest, pointer, "text editor", 2)
        open_file("Handbook.txt")
        capture("editor-opened-sample")
        c.key(guest, "ctrl", "end")
        c.type_text(guest, " edited")
        c.key(guest, "ctrl", "s")
        capture("editor-direct-save")

        open_file("Large.txt")
        capture("editor-size-rejection")
        pointer.desktop(54010, True)

        open_file("InvalidText.txt")
        capture("editor-invalid-text")
        pointer.desktop(54010, True)

    assert ui.s.s.document(disk, "/Users/Owner/Documents/Handbook.txt") == b"Handbook sample edited"


if __name__ == "__main__":
    main()
