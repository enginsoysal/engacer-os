"""Capture native M14.11 window menu, snapping, moving and keyboard switching tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-window-controls-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-window-controls")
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


        f = t.f

        def menu(action=None):
            c.key(guest, "alt", "spc")
            if action is not None:
                f.menu(guest, pointer, action)

        t.launch(guest, pointer, "files", 1)
        menu()
        capture("window-system-menu")
        f.menu(guest, pointer, 44002)
        capture("window-snap-left")
        menu(44001)
        capture("window-restored-from-snap")
        menu(44003)
        capture("window-snap-right")
        menu(44001)

        initial = f.model(guest)[1]
        menu(44004)
        c.key(guest, "right")
        c.key(guest, "down")
        capture("window-keyboard-move")
        c.key(guest, "esc")
        assert f.model(guest)[1] == initial
        capture("window-move-cancelled")

        t.launch(guest, pointer, "text editor", 2)
        initial = f.model(guest)[1]
        menu(44005)
        c.key(guest, "right")
        c.key(guest, "down")
        c.key(guest, "ret")
        capture("window-keyboard-size")
        assert f.model(guest)[1] != initial

        c.key(guest, "alt", "tab")
        capture("window-keyboard-switcher")
        c.key(guest, "esc")


if __name__ == "__main__":
    main()
