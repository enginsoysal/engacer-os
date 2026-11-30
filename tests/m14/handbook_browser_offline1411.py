"""Capture native M14.11 Browser offline status and local HTML tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui
from inspect_native2 import StoppedDisk, library


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-browser-offline-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-browser-offline")
    volume = StoppedDisk(disk, library())
    try:
        volume.put("/Users/Owner/Documents/Handbook.html",
                   b"<h1>Local handbook example</h1><p>Opened from Documents.</p>")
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



        t.launch(guest, pointer, "browser", 17)
        pointer.desktop(15005, True)
        capture("browser-missing-adapter", 15100)
        assert "No supported network adapter" in t.f.app(guest)["notice"]

        t.close_all(guest, pointer)
        t.launch(guest, pointer, "files", 1)
        pointer.desktop(94, True)
        row = t.f.item(guest, pointer, "Handbook.html")
        capture("browser-local-file-selected", row)
        c.key(guest, "ret")
        capture("browser-local-html")
        assert any(record["app"] == 17 for record in t.records(guest))


if __name__ == "__main__":
    main()
