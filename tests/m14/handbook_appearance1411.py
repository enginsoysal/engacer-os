"""Capture native M14.11 Settings appearance preview and persistence tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-appearance-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-appearance")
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


        first = t.launch(guest, pointer, "settings", 3)
        pointer.desktop(59000, True)
        initial = c.dark(guest)
        action = 44 if initial else 43
        capture("appearance-preview", action)
        assert c.dark(guest) != initial

        second = t.launch(guest, pointer, "settings", 3)
        capture("appearance-other-window", 59000)
        assert second["token"] != first["token"]
        t.focus(guest, pointer, first)
        capture("appearance-cancelled", 59005)
        assert c.dark(guest) == initial

        pointer.desktop(action, True)
        marker = len(guest.log())
        pointer.desktop(47, True)
        guest.wait("M11_APPEARANCE_SAVED", marker)
        capture("appearance-applied")
        expected = c.dark(guest)
        assert expected != initial

    boot = ui.guest(work / "disk-only", disk, media="installed", ready="M7_DESKTOP_READY",
                    resolution=(1920, 1080), ram=512)
    ui.s.normal_boot(boot, work / "desktop" / "vars.fd")
    with boot as guest:
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        assert c.dark(guest) == expected
        t.launch(guest, pointer, "settings", 3)
        capture("appearance-after-restart", 59000)


if __name__ == "__main__":
    main()
