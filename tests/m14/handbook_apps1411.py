"""Capture default M14.11 app windows from a disposable installed QEMU clone."""
import hashlib
import json
import os
from pathlib import Path
import re
import sys

import replay7

replay7.REPLACEMENTS.append(("EngacerOS-M14STAGE2", "EngacerOS-M14STAGE11"))
sys.meta_path.insert(0, replay7.ReplayLoader())
from inspect_native2 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-app-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook")
    catalog = (ROOT / "include/engine/desktop/catalog74.h").read_text()
    apps = [(name, int(kind), title) for name, kind, title in
            re.findall(r'X\(([a-z]+),(\d+),\w+,"([^"]+)",', catalog)]
    profile = json.loads((ROOT / "distros/engacer-desktop-m14.json").read_bytes())
    assert {name for name, _, _ in apps} == set(profile["desktop"]["applications"])
    receipt = target / "results.json"
    previous = json.loads(receipt.read_bytes()) if receipt.exists() else None
    results = previous["captures"] if previous else {}
    if previous:
        assert previous["build_id"] == baseline["build_id"]
        assert previous["fixture_sha256"] == proof["source_sha256"]
        for capture in results.values():
            assert hashlib.sha256((target / capture["screenshot"]).read_bytes()).hexdigest() == capture["sha256"]
    report = dict(build_id=baseline["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=proof["source_sha256"], captures=results)
    with ui.guest(work / "desktop", disk, media="installed", ready="M7_DESKTOP_READY",
                  resolution=(1920, 1080), ram=512) as guest:
        ui.s.normal_boot(guest)
        assert "M7_DESKTOP_READY build=" + baseline["build_id"] in guest.log()
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        for name, kind, title in apps:
            t.close_all(guest, pointer)
            if name in results:
                continue
            query = "recovery" if name == "recovery" else title.lower()
            t.launch(guest, pointer, query, kind)
            pointer.drain()
            guest.qmp("stop")
            try:
                ui.raw_shot(guest, target, name, True)
            finally:
                guest.qmp("cont")
            results[name] = dict(app=title, screenshot=name + ".png",
                                 sha256=hashlib.sha256((target / (name + ".png")).read_bytes()).hexdigest())
            (target / "results.json").write_bytes((json.dumps(report, indent=2) + "\n").encode())
            print(f"Captured {title}", flush=True)


if __name__ == "__main__":
    main()
