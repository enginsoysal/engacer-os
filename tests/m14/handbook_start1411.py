"""Capture native M14.11 Start customization and restart protection tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-start-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-start")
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


        def label(value):
            c.key(guest, "ctrl", "a")
            c.type_text(guest, value)
            c.key(guest, "ret")
            pointer.drain()

        pointer.desktop(0, True)
        pointer.desktop(42007, True)
        capture("start-new-category", 42010)
        label("Handbook")
        capture("start-category-created")
        capture("start-rename-category", 42011)
        label("Favorites")
        capture("start-category-hidden", 42012)
        capture("start-category-shown", 42012)
        capture("start-category-reordered", 42013)
        capture("start-pins-management", 42029)
        capture("start-taskbar-aligned", 42030)
        capture("start-taskbar-center", 42018)
        capture("start-defaults-review", 42009)
        capture("start-defaults-applied", 42023)
        c.key(guest, "esc")
        c.key(guest, "esc")

        t.launch(guest, pointer, "text editor", 2)
        c.type_text(guest, "Unsaved handbook example")
        pointer.desktop(0, True)
        pointer.desktop(42019, True)
        t.f.menu(guest, pointer, 42020)
        assert c.flag(guest, "start_confirm11") == 1
        capture("start-restart-blocked", 42023)
        assert any(record["app"] == 2 for record in t.records(guest))
        assert not c.flag(guest, "start_confirm11")


if __name__ == "__main__":
    main()
