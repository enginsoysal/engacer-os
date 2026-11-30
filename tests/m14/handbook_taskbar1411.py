"""Capture native M14.11 taskbar groups and window review tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-taskbar-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-taskbar")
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


        f = t.f

        def right_group(kind):
            x, y, width, height, *_ = c.control(guest, 43100 + kind)
            f.right(guest, pointer, x + width // 2, y + height // 2)

        first = t.launch(guest, pointer, "files", 1)
        capture("taskbar-files-minimized", 43101)
        assert t.records(guest)[0]["minimized"]
        capture("taskbar-files-restored", 43101)
        assert not t.records(guest)[0]["minimized"]
        t.launch(guest, pointer, "files", 1)
        pointer.desktop(94, True)
        capture("taskbar-window-chooser", 43101)
        f.menu(guest, pointer, 43020 + first["slot"])
        assert f.model(guest)[0] == first["slot"]
        right_group(1)
        capture("taskbar-files-context")
        c.key(guest, "esc")
        t.close_all(guest, pointer)

        t.launch(guest, pointer, "text editor", 2)
        c.type_text(guest, "Keep my handbook example")
        right_group(2)
        f.menu(guest, pointer, 31001)
        capture("taskbar-editor-close-review")
        capture("taskbar-editor-kept", 61)
        pointer.desktop(54001, True)
        right_group(2)
        capture("taskbar-picker-protects-window")
        c.key(guest, "esc")
        pointer.desktop(54010, True)

        pointer.desktop(0, True)
        pointer.desktop(42007, True)
        capture("taskbar-customize", 42030)
        pointer.desktop(43302, True)
        capture("taskbar-reordered", 42034)


if __name__ == "__main__":
    main()
