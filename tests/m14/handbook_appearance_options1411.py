"""Capture native M14.11 appearance palettes, wallpaper patterns and interface preview tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-appearance-options-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-style-options")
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


        t.launch(guest, pointer, "settings", 3)
        pointer.desktop(59000, True)
        for action, name in (
            (40, "appearance-accent-mint"), (41, "appearance-accent-lavender"),
            (42, "appearance-accent-amber"), (59010, "appearance-accent-default"),
            (45001, "appearance-wallpaper-night"), (45002, "appearance-wallpaper-paper"),
            (45000, "appearance-wallpaper-ocean"), (45003, "appearance-pattern-solid"),
            (45003, "appearance-pattern-horizon"), (45003, "appearance-pattern-gradient"),
        ):
            capture(name, action)

        pointer.desktop(41, True)
        capture("appearance-defaults-staged", 59006)
        pointer.desktop(59005, True)
        pointer.desktop(59003, True)
        pointer.desktop(59007, True)
        capture("interface-preview-button", 60100)
        capture("interface-preview-selection", 60101)
        pointer.desktop(60102, True)
        c.type_text(guest, "Handbook text")
        capture("interface-preview-text")


if __name__ == "__main__":
    main()
