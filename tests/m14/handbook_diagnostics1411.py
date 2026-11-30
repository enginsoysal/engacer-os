"""Capture native M14.11 Terminal file commands and System Monitor diagnostics tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-diagnostics-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-diagnostics")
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


        t.launch(guest, pointer, "terminal", 7)
        path = "/Users/Owner/Documents/TerminalSample.txt"
        for command, screenshot in (
            ("volume", "terminal-volume"),
            ("ls", "terminal-list"),
            (f"write {path} Sample text", "terminal-write-sample"),
            (f"cat {path}", "terminal-read-sample"),
            (f"rm {path}", "terminal-remove-sample"),
            (f"cat {path}", "terminal-missing-sample"),
        ):
            c.type_text(guest, command)
            c.key(guest, "ret")
            capture(screenshot)

        assert path not in t.f.entries(guest)
        capture("terminal-cleared", 83)
        c.type_text(guest, "exit")
        c.key(guest, "ret")
        pointer.drain()
        assert all(record["app"] != 7 for record in t.records(guest))

        t.launch(guest, pointer, "system monitor", 6)
        marker = len(guest.log())
        pointer.desktop(65, True)
        guest.wait("M7_APP_ISOLATION_PASS", marker)
        capture("monitor-isolation-test")
        marker = len(guest.log())
        pointer.desktop(72, True)
        guest.wait("M7_MEMORY_LIMIT_ACTIVE", marker)
        capture("monitor-budget-limited")
        pointer.desktop(72, True)
        guest.wait("M7_MEMORY_LIMIT_RESTORED", marker)
        capture("monitor-budget-restored")


if __name__ == "__main__":
    main()
