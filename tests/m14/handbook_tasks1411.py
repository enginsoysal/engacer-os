"""Capture documented M14.11 Calculator, Calendar and Clock task states."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-task-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-tasks")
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

        t.launch(guest, pointer, "calculator", 4)
        for action in (13010, 13003, 13015, 13017):
            pointer.desktop(action, True)
        capture("calculator-divide-by-zero")
        capture("calculator-cleared", 13004)

        t.close_all(guest, pointer)
        t.launch(guest, pointer, "calendar", 9)
        capture("calendar-previous-month", 10050)
        capture("calendar-select-day", 10103)
        c.type_text(guest, "handbook sample note")
        capture("calendar-note-saved", 10052)
        capture("calendar-note-cleared", 10053)

        t.close_all(guest, pointer)
        t.launch(guest, pointer, "clock", 8)
        for name, action in (("clock-world", 10020), ("clock-timer", 10021),
                             ("clock-stopwatch", 10022), ("clock-alarm", 10023)):
            capture(name, action)


if __name__ == "__main__":
    main()
