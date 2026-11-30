"""Capture native M14.11 Windows Apps installer lifecycle tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-windows-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-windows")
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
        capture("windows-apps-initial")
        capture("windows-apps-picker", 12013)
        pointer.desktop(54017, True)
        row = t.f.entries(guest)["/Users/Owner/Downloads/7z2606-x64.msi"]["index"]
        for _ in range(128):
            if t.f.has(guest, 55000 + row):
                break
            pointer.desktop(54023, True)
        pointer.desktop(55000 + row, True)
        capture("windows-apps-file-selected")
        pointer.desktop(54011, True)
        capture("windows-apps-msi-reviewed", 12000)
        capture("windows-apps-install-review", 12001)
        marker = len(guest.log())
        pointer.desktop(12003, True)
        guest.wait("M8_JOB_DONE code=0x0000000000000000", marker, timeout=240)
        capture("windows-apps-installed")
        capture("windows-apps-inventory", 12208)
        capture("windows-apps-registered", 12200)

        pointer.desktop(12302, True)
        capture("windows-apps-repair-review")
        marker = len(guest.log())
        pointer.desktop(12003, True)
        guest.wait("M8_JOB_DONE code=0x0000000000000000", marker, timeout=240)
        capture("windows-apps-repaired")

        capture("windows-apps-removal-review", 12002)
        marker = len(guest.log())
        pointer.desktop(12003, True)
        guest.wait("M8_JOB_DONE code=0x0000000000000000", marker, timeout=240)
        capture("windows-apps-removed")
        assert "/Users/Owner/Documents/Welcome.txt" in t.f.entries(guest)


if __name__ == "__main__":
    main()
