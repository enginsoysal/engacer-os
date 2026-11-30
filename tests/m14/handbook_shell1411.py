"""Capture native M14.11 system tray and Start controls tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-shell-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-shell")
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


        c.key(guest, "meta_l", "a")
        capture("shell-quick-settings")
        assert c.flag(guest, "tray_open12") == 1
        capture("shell-tray-muted", 58012)
        pointer.desktop(58012, True)
        capture("shell-tray-usb", 58002)
        capture("shell-tray-calendar", 58006)
        capture("shell-tray-previous-month", 58020)
        capture("shell-tray-today", 58022)
        capture("shell-calendar-app", 58023)
        t.close_all(guest, pointer)

        pointer.desktop(0, True)
        capture("shell-start-all", 42001)
        capture("shell-start-customize", 42007)
        capture("shell-start-categories", 42028)
        pointer.desktop(42008, True)
        if not c.flag(guest, "launcher"):
            pointer.desktop(0, True)
        capture("shell-power-menu", 42019)
        t.f.menu(guest, pointer, 42020)
        assert c.flag(guest, "start_confirm11") == 1
        capture("shell-restart-review")
        capture("shell-power-cancelled", 42022)


if __name__ == "__main__":
    main()
