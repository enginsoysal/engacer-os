"""Capture native M14.11 Calculator functions and Calendar note guards tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-calculator-calendar-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-calc-calendar")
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

        def example(value, action, name):
            pointer.desktop(13004, True)
            c.type_text(guest, value)
            capture(name, action)

        c.type_text(guest, "12.5")
        pointer.desktop(13018, True)
        c.type_text(guest, "2.5")
        capture("calculator-decimal-sum", 13017)
        example("25", 13019, "calculator-percent")
        example("5", 13014, "calculator-change-sign")

        pointer.desktop(13101, True)
        for value, action, name in (
            ("30", 13020, "calculator-sine"),
            ("60", 13021, "calculator-cosine"),
            ("2", 13022, "calculator-natural-log"),
            ("9", 13023, "calculator-square-root"),
            ("4", 13024, "calculator-square"),
            ("4", 13025, "calculator-reciprocal"),
        ):
            example(value, action, name)

        pointer.desktop(13102, True)
        for value, action, name in (
            ("10", 13026, "calculator-km-to-mi"),
            ("10", 13027, "calculator-mi-to-km"),
            ("10", 13028, "calculator-kg-to-lb"),
            ("10", 13029, "calculator-lb-to-kg"),
            ("20", 13030, "calculator-c-to-f"),
            ("68", 13031, "calculator-f-to-c"),
        ):
            example(value, action, name)

        t.close_all(guest, pointer)
        t.launch(guest, pointer, "calendar", 9)
        pointer.desktop(10050, True)
        pointer.desktop(10103, True)
        c.type_text(guest, "pending handbook note")
        capture("calendar-unsaved-date-guard", 10104)
        c.key(guest, "ctrl", "s")
        pointer.desktop(10104, True)
        capture("calendar-note-reopened", 10103)
        capture("calendar-next-month", 10051)


if __name__ == "__main__":
    main()
