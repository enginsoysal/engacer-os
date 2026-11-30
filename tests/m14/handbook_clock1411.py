"""Capture native M14.11 Clock controls and timer completion tasks."""
import hashlib
import json
import os
import time
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-clock-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-clock")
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


        t.launch(guest, pointer, "clock", 8)
        pointer.desktop(10020, True)
        capture("clock-time-zone-changed", 10030)
        pointer.desktop(10022, True)
        pointer.desktop(10035, True)
        time.sleep(2)
        capture("clock-watch-running")
        capture("clock-watch-paused", 10035)
        capture("clock-watch-reset", 10036)

        pointer.desktop(10023, True)
        pointer.desktop(10037, True)
        pointer.desktop(10038, True)
        capture("clock-alarm-enabled", 10039)
        capture("clock-alarm-disabled", 10039)

        pointer.desktop(10021, True)
        for _ in range(4):
            pointer.desktop(10031, True)
        capture("clock-timer-running", 10033)
        capture("clock-timer-cancelled", 10034)
        pointer.desktop(10033, True)
        pointer.close_app(8, True)

        address, size = ui.symbol("shell_notice", installed=True)
        deadline = time.monotonic() + 150
        while not ui.memory(guest, address, size).startswith(b"Clock: your timer has finished."):
            if time.monotonic() > deadline:
                raise TimeoutError("Clock timer notification did not appear")
            time.sleep(.5)
        capture("clock-timer-completion")


if __name__ == "__main__":
    main()
