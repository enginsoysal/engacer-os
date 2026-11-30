"""Capture native M14.11 Files commands and permanent removal reviews tasks."""
import hashlib
import json
import os
import time
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-file-actions-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-file-actions")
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

        def finish_job():
            pointer.drain()
            deadline = time.monotonic() + 30
            while c.flag(guest, "file_job_state11"):
                if time.monotonic() > deadline:
                    raise TimeoutError("Files transfer did not finish")
                time.sleep(.05)
            pointer.drain()
            assert not c.flag(guest, "file_job_error11")

        def select(name):
            pointer.desktop(f.item(guest, pointer, name), True)


        def command(action):
            if f.has(guest, action):
                pointer.desktop(action, True)
            else:
                pointer.desktop(52000, True)
                f.menu(guest, pointer, action)

        t.launch(guest, pointer, "files", 1)
        pointer.desktop(94, True)
        command(40018)
        capture("files-create-text-dialog")
        c.key(guest, "ctrl", "a")
        c.type_text(guest, "Note.txt")
        c.key(guest, "ret")
        path = "/Users/Owner/Documents/"
        assert path + "Note.txt" in f.entries(guest)

        selected = f.item(guest, pointer, "Note.txt")
        x, y, width, height, *_ = c.control(guest, selected)
        f.right(guest, pointer, x + width // 2, y + height // 2)
        capture("files-item-context-menu")
        f.menu(guest, pointer, 40008)
        capture("files-item-properties")
        c.key(guest, "esc")

        c.key(guest, "f2")
        capture("files-rename-dialog")
        c.key(guest, "ctrl", "a")
        c.type_text(guest, "Renamed.txt")
        c.key(guest, "ret")
        assert path + "Renamed.txt" in f.entries(guest)
        select("Renamed.txt")
        c.key(guest, "ctrl", "x")
        pointer.desktop(93, True)
        c.key(guest, "ctrl", "v")
        finish_job()
        assert path + "Renamed.txt" not in f.entries(guest)
        capture("files-move-result")
        command(40034)
        capture("files-job-details")
        c.key(guest, "esc")
        command(40011)
        finish_job()
        pointer.desktop(94, True)
        assert path + "Renamed.txt" in f.entries(guest)
        capture("files-move-undone")

        select("Renamed.txt")
        c.key(guest, "delete")
        finish_job()
        f.visit(guest, pointer, "/System/Recycle/Owner")
        pointer.desktop(1000, True)
        c.key(guest, "delete")
        capture("files-permanent-review")
        c.key(guest, "esc")
        _, (x, y, _, _) = f.model(guest)
        f.right(guest, pointer, x + 450, y + 450)
        f.menu(guest, pointer, 40007)
        capture("files-empty-bin-review")
        c.key(guest, "esc")
        capture("files-empty-bin-cancelled")


if __name__ == "__main__":
    main()
