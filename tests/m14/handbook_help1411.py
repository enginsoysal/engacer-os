"""Capture native M14.11 offline Help pages and contextual keyboard help."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui
import access_observe16 as access


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-help-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-help")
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

        t.launch(guest, pointer, "help", 18)
        pages = [t.f.app(guest)["offset"]]
        capture("help-page-1")
        for page in range(2, 20):
            pointer.desktop(10002, True)
            offset = t.f.app(guest)["offset"]
            if offset == pages[-1]:
                break
            assert offset > pages[-1]
            pages.append(offset)
            capture(f"help-page-{page}")
        else:
            raise AssertionError("Help did not reach its last page")
        pointer.desktop(10001, True)
        assert t.f.app(guest)["offset"] == pages[-2]
        capture("help-previous")

        t.close_all(guest, pointer)
        window = t.launch(guest, pointer, "settings", 3)
        access.tab_to(guest, 59004, window["token"])
        c.key(guest, "f1")
        assert access.semantic(guest, "access_help_item16")["label"] == "Accessibility"
        capture("help-focused-control")
        c.key(guest, "esc")
        assert access.focus(guest) == (1, window["token"], 59004)
        capture("help-focus-restored")


if __name__ == "__main__":
    main()
