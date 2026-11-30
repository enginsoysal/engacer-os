"""Capture native M14.11 Files transfer conflict choices and protected items tasks."""
import hashlib
import json
import os
import time
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-file-conflicts-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-file-conflicts")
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


        t.launch(guest, pointer, "files", 1)
        pointer.desktop(93, True)
        c.key(guest, "ctrl", "v")
        capture("files-paste-empty-clipboard")
        if f.has(guest, 40018):
            pointer.desktop(40018, True)
        else:
            pointer.desktop(52000, True)
            f.menu(guest, pointer, 40018)
        c.key(guest, "ctrl", "a")
        c.type_text(guest, "Welcome.txt")
        c.key(guest, "ret")

        pointer.desktop(94, True)
        select("Welcome.txt")
        c.key(guest, "ctrl", "c")
        pointer.desktop(93, True)
        c.key(guest, "ctrl", "v")
        assert c.flag(guest, "file_dialog_state11") == 2
        capture("files-conflict-cancelled", 40021)

        c.key(guest, "ctrl", "v")
        pointer.desktop(40023, True)
        finish_job()
        capture("files-conflict-skipped")

        c.key(guest, "ctrl", "v")
        pointer.desktop(40024, True)
        finish_job()
        capture("files-conflict-replaced")

        f.visit(guest, pointer, "/")
        action = f.item(guest, pointer, "System")
        x, y, width, height, *_ = c.control(guest, action)
        f.right(guest, pointer, x + width // 2, y + height // 2)
        capture("files-protected-context")
        c.key(guest, "esc")
        c.key(guest, "ctrl", "x")
        capture("files-protected-cut-refused")
        assert "/System" in f.entries(guest)

    assert ui.s.s.document(disk, "/Users/Owner/Desktop/Welcome.txt") == ui.s.s.document(
        disk, "/Users/Owner/Documents/Welcome.txt"
    )


if __name__ == "__main__":
    main()
