"""Capture native M14.11 the app-owned executable picker and original window tasks."""
import hashlib
import json
import os
import time
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-app-launch-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-app-launch")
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


        t.launch(guest, pointer, "windows apps", 19)
        pointer.desktop(12001, True)
        marker = len(guest.log())
        pointer.desktop(12003, True)
        guest.wait("M8_JOB_DONE code=0x0000000000000000", marker, timeout=240)

        pointer.desktop(12208, True)
        pointer.desktop(12200, True)
        capture("windows-owned-executable-picker", 12301)
        product = "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"
        row = t.f.entries(guest)[product + "/7zFM.exe"]["index"]
        for _ in range(128):
            if t.f.has(guest, 55000 + row):
                break
            pointer.desktop(54023, True)
        pointer.desktop(55000 + row, True)
        capture("windows-owned-executable-selected")
        marker = len(guest.log())
        pointer.desktop(54011, True)
        guest.wait("M8_CPL3_CREATED", marker)
        deadline = time.monotonic() + 30
        while len(t.records(guest)) < 2:
            if time.monotonic() > deadline:
                raise TimeoutError("The chosen application's original window did not appear")
            time.sleep(.1)
        capture("windows-owned-executable-opened")


if __name__ == "__main__":
    main()
