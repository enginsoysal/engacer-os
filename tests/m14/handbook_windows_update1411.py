"""Capture native M14.11 Windows Apps update and unsupported installer review tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui
from inspect_native2 import StoppedDisk, library


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-windows-update-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-windows-update")
    fixture = ROOT / "build/m14-native/stage10/app-lifecycle/update-package/EngacerOS-7zip-update-fixture.msi"
    downloads = "/Users/Owner/Downloads/"
    volume = StoppedDisk(disk, library())
    try:
        volume.put(downloads + fixture.name, fixture.read_bytes())
        volume.put(downloads + "Invalid.msi", b"Handbook intentionally invalid installer.")
    finally:
        volume.close()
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


        def review(filename):
            pointer.desktop(12013, True)
            pointer.desktop(54017, True)
            row = t.f.entries(guest)[downloads + filename]["index"]
            for _ in range(128):
                if t.f.has(guest, 55000 + row):
                    break
                pointer.desktop(54023, True)
            pointer.desktop(55000 + row, True)
            pointer.desktop(54011, True)
            pointer.desktop(12000, True)

        def finish():
            marker = len(guest.log())
            pointer.desktop(12003, True)
            guest.wait("M8_JOB_DONE code=0x0000000000000000", marker, timeout=240)

        t.launch(guest, pointer, "windows apps", 19)
        review("7z2606-x64.msi")
        pointer.desktop(12001, True)
        finish()
        review(fixture.name)
        capture("windows-update-available")
        capture("windows-update-review", 12303)
        finish()
        capture("windows-update-completed")
        review("Invalid.msi")
        capture("windows-invalid-msi-review")
        assert not t.f.has(guest, 12001) and not t.f.has(guest, 12303)


if __name__ == "__main__":
    main()
