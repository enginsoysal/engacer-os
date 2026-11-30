"""Capture native M14.11 the bundled Windows 7-Zip console and archive actions tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-7zip-tools-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-7zip-tools")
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


        def task(action):
            marker = len(guest.log())
            pointer.desktop(action, True, settle=False)
            guest.wait("M8_JOB_DONE code=0x0000000000000000", marker, timeout=240)

        t.launch(guest, pointer, "windows apps", 19)
        pointer.desktop(12001, True)
        task(12003)
        capture("windows-7zip-package-details", 12014)
        task(12005)
        capture("windows-7zip-console-output")
        task(12006)
        capture("windows-7zip-archive-created")
        task(12007)
        capture("windows-7zip-archive-extracted")
        capture("windows-7zip-licenses", 12011)

    documents = "/Users/Owner/Documents/"
    name = "EngineOS-Windows.txt"
    original = ui.s.s.document(disk, documents + name)
    extracted = ui.s.s.document(disk, documents + "EngineOS-Windows-Extracted/" + name)
    assert original == extracted
    report["sample_sha256"] = hashlib.sha256(original).hexdigest()
    (target / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
