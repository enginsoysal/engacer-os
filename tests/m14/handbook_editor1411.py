"""Capture native M14.11 Text Editor and file picker tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-editor-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-editor")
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

        def filename(text):
            pointer.desktop(54020, True)
            c.key(guest, "ctrl", "a")
            c.type_text(guest, text)

        t.launch(guest, pointer, "text editor", 2)
        c.type_text(guest, "Engacer handbook sample")
        capture("editor-typed")
        capture("editor-save-as", 54001)
        pointer.desktop(54017, True)
        filename("Handbook.txt")
        capture("editor-save-name")
        capture("editor-saved", 54011)
        assert "/Users/Owner/Downloads/Handbook.txt" in t.f.entries(guest)

        pointer.desktop(54001, True)
        pointer.desktop(54017, True)
        filename("Handbook.txt")
        capture("editor-replace-review", 54011)
        capture("editor-replace-cancelled", 54010)

        capture("editor-open-picker", 54000)
        capture("editor-open-documents", 54016)
        pointer.desktop(54010, True)

        c.key(guest, "end")
        c.type_text(guest, " unsaved edit")
        c.key(guest, "alt", "f4")
        capture("editor-unsaved-close-review")


if __name__ == "__main__":
    main()
