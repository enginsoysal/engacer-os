"""Capture native M14.11 Files navigation and filtering tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-files-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-files")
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
        t.launch(guest, pointer, "files", 1)
        capture("files-home")
        capture("files-documents", 94)
        assert f.app(guest)["path"] == "/Users/Owner/Documents"
        for name in ("Alpha", "Alpine", "Beta"):
            f.create(guest, pointer, name, True)
        capture("files-folders")

        c.key(guest, "ctrl", "f")
        c.type_text(guest, "alp")
        assert set(f.names(guest)) == {"Alpha", "Alpine"}
        capture("files-name-filter")
        capture("files-filter-icons", 40012)
        c.key(guest, "ctrl", "f")
        c.key(guest, "ctrl", "a")
        c.type_text(guest, "no match")
        assert not f.names(guest)
        capture("files-no-matches")
        c.key(guest, "esc")
        c.key(guest, "esc")
        capture("files-sort-menu", 40013)
        c.key(guest, "esc")

        f.visit(guest, pointer, "Beta")
        capture("files-open-folder")
        capture("files-back", 90)
        capture("files-forward", 91)
        capture("files-parent", 24)
        capture("files-usb-empty", 21000)


if __name__ == "__main__":
    main()
