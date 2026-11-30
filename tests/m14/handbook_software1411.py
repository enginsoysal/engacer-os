"""Capture native M14.11 Software Manager and package lifecycle screens."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-software-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-software")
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

        t.launch(guest, pointer, "software manager", 11)
        entries = t.f.entries(guest)
        program = "/Applications/TextEditor/program.elf"
        document = "/Users/Owner/Documents/Welcome.txt"
        assert program in entries and document in entries
        original = entries[document]

        capture("software-catalog-first-page")
        capture("software-remove-review", 10302)
        capture("software-remove-cancelled", 10003)
        assert program in t.f.entries(guest)
        pointer.desktop(10302, True)
        capture("software-editor-removed", 10004)
        entries = t.f.entries(guest)
        assert program not in entries and entries[document] == original
        capture("software-editor-installed", 10302)
        entries = t.f.entries(guest)
        assert program in entries and entries[document] == original

        capture("software-catalog-next-page", 10002)
        capture("software-catalog-previous-page", 10001)


if __name__ == "__main__":
    main()
