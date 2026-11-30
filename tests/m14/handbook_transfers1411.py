"""Capture native M14.11 Files transfers and Recycle Bin tasks."""
import hashlib
import json
import os
import time
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-transfers-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-transfers")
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
        pointer.desktop(94, True)
        select("Welcome.txt")
        capture("files-more-actions", 52000)
        c.key(guest, "esc")
        c.key(guest, "ctrl", "c")
        pointer.desktop(93, True)
        c.key(guest, "ctrl", "v")
        finish_job()
        path = "/Users/Owner/Desktop/Welcome.txt"
        assert path in f.entries(guest)
        capture("files-copy-pasted")
        c.key(guest, "ctrl", "v")
        assert c.flag(guest, "file_dialog_state11") == 2
        capture("files-copy-conflict")
        pointer.desktop(40022, True)
        finish_job()
        assert "/Users/Owner/Desktop/Welcome (2).txt" in f.entries(guest)
        capture("files-copy-keep-both")

        select("Welcome.txt")
        c.key(guest, "delete")
        finish_job()
        assert path not in f.entries(guest)
        f.visit(guest, pointer, "/System/Recycle/Owner")
        capture("files-recycle-bin")
        pointer.desktop(1000, True)
        if f.has(guest, 40005):
            pointer.desktop(40005, True)
        else:
            pointer.desktop(52000, True)
            f.menu(guest, pointer, 40005)
        finish_job()
        assert path in f.entries(guest)
        pointer.desktop(93, True)
        capture("files-recycle-restored")


if __name__ == "__main__":
    main()
