"""Capture native M14.11 display, input, accessibility and Settings search tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-preferences-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-preferences")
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
        pointer.desktop(59001, True)
        capture("settings-display-150-preview", 112)
        assert c.flag(guest, "scale73") == 3
        capture("settings-display-cancelled", 59005)
        assert c.flag(guest, "scale73") == 2

        pointer.desktop(59002, True)
        capture("settings-input-slow", 59022)
        capture("settings-input-dvorak", 20006)
        pointer.desktop(20005, True)
        capture("settings-input-fast", 59020)
        pointer.desktop(59021, True)

        pointer.desktop(59004, True)
        capture("settings-high-contrast", 60010)
        capture("settings-reduced-motion", 60011)
        assert c.flag(guest, "access_flags16") == 3
        capture("settings-accessibility-reset", 60012)
        assert c.flag(guest, "access_flags16") == 0

        c.key(guest, "ctrl", "f")
        c.type_text(guest, "wallpaper")
        capture("settings-search-results")
        c.key(guest, "ctrl", "a")
        c.type_text(guest, "missing")
        capture("settings-search-no-matches")


if __name__ == "__main__":
    main()
