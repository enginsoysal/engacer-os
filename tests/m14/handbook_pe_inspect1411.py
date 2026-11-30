"""Capture native M14.11 Windows Apps PE file inspection tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui
from inspect_native2 import StoppedDisk, library


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-pe-inspect-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-pe-inspect")
    fixture = ROOT / "build/m14-native/stage11/modern-dotnet/payload/DotnetProbe.exe"
    downloads = "/Users/Owner/Downloads/"
    volume = StoppedDisk(disk, library())
    try:
        volume.put(downloads + fixture.name, fixture.read_bytes())
        volume.put(downloads + "Invalid.exe", b"Handbook intentionally invalid executable.")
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



        def inspect(filename, result="M8_JOB_DONE"):
            pointer.desktop(12012, True)
            pointer.desktop(54017, True)
            row = t.f.entries(guest)[downloads + filename]["index"]
            for _ in range(128):
                if t.f.has(guest, 55000 + row):
                    break
                pointer.desktop(54023, True)
            pointer.desktop(55000 + row, True)
            marker = len(guest.log())
            pointer.desktop(54011, True)
            guest.wait(result, marker, timeout=90)
            return guest.log()[marker:]

        t.launch(guest, pointer, "windows apps", 19)
        capture("windows-pe-inspect-picker", 12012)
        pointer.desktop(54010, True)
        output = inspect(fixture.name)
        assert "M8_JOB_DONE code=0x0000000000000000" in output
        capture("windows-pe-inspect-result")
        inspect("Invalid.exe", "M8_JOB_FAILED")
        capture("windows-pe-inspect-invalid")


if __name__ == "__main__":
    main()
