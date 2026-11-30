"""Capture native M14.11 appearance save failure with retained work tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-preference-error-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-preference-error")
    captures = {}
    report = dict(build_id=baseline["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=proof["source_sha256"], captures=captures)
    fault = {"event": "write_aio", "errno": 5, "once": True, "immediately": True}
    with ui.guest(work / "desktop", disk, media="installed", ready="M7_DESKTOP_READY",
                  resolution=(1920, 1080), ram=512, fault=fault) as guest:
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


        editor = t.launch(guest, pointer, "text editor", 2)
        c.type_text(guest, "Keep unsaved handbook work")
        t.launch(guest, pointer, "settings", 3)
        initial = c.dark(guest)
        pointer.desktop(44 if initial else 43, True)
        marker = len(guest.log())
        pointer.desktop(47, True)
        guest.wait("M11_APPEARANCE_SAVE_FAILED", marker)
        capture("appearance-save-error")
        assert c.dark(guest) != initial
        capture("appearance-failed-preview-cancelled", 59005)
        assert c.dark(guest) == initial
        t.focus(guest, pointer, editor)
        capture("appearance-write-error-editor-kept")


if __name__ == "__main__":
    main()
