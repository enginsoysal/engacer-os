"""Capture native M14.11 screensaver choices and display refusal tasks."""
import hashlib
import json
import os
import time
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-screensaver-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-screensaver")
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


        def wait_phase(expected):
            deadline = time.monotonic() + 10
            while c.flag(guest, "saver_phase21") != expected:
                if time.monotonic() > deadline:
                    raise TimeoutError(f"Screensaver did not reach phase {expected}")
                time.sleep(.05)

        t.launch(guest, pointer, "settings", 3)
        pointer.desktop(59001, True)
        capture("settings-display-200-refused", 113)
        assert c.flag(guest, "scale73") == 2
        capture("settings-display-automatic", 110)
        pointer.desktop(59000, True)
        pointer.desktop(60200, True)
        pointer.desktop(60202, True)
        pointer.desktop(60204, True)

        for name, style in (("logo", 60206), ("clock", 60207), ("blank", 60208)):
            pointer.desktop(style, True)
            pointer.desktop(60209, True)
            wait_phase(2)
            capture(f"screensaver-{name}-preview")
            c.key(guest, "esc")
            wait_phase(0)

        capture("screensaver-applied", 60210)
        pointer.desktop(60205, True)
        pointer.desktop(60201, True)
        capture("screensaver-unsaved-off")
        capture("screensaver-settings-cancelled", 60211)
        capture("screensaver-defaults-preview", 60212)
        pointer.desktop(60211, True)


if __name__ == "__main__":
    main()
