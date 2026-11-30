"""Capture native M14.11 Software Manager in-use package protection tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-software-in-use-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-software-in-use")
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


        software = t.launch(guest, pointer, "software manager", 11)
        capture("software-catalog-open-app", 10204)
        assert any(record["app"] == 4 for record in t.records(guest))
        t.focus(guest, pointer, software)
        pointer.desktop(10304, True)
        capture("software-in-use-refusal", 10004)
        assert "Close every window" in t.f.app(guest)["notice"]

        pointer.close_app(4, True)
        t.focus(guest, pointer, software)
        capture("software-after-app-closed", 10004)
        assert "/Applications/Calculator/program.elf" not in t.f.entries(guest)

        pointer.desktop(0, True)
        pointer.desktop(42004, True)
        c.type_text(guest, "calculator")
        capture("software-removed-start-search")
        c.key(guest, "esc")
        t.focus(guest, pointer, software)
        capture("software-calculator-restored", 10304)
        assert "/Applications/Calculator/program.elf" in t.f.entries(guest)


if __name__ == "__main__":
    main()
