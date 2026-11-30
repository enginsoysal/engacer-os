"""Capture native M14.11 Open with, desktop shortcuts and Start pins tasks."""
import hashlib
import json
import os
import time
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-shortcuts-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-shortcuts")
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



        def item_menu(name):
            action = f.item(guest, pointer, name)
            x, y, width, height, *_ = c.control(guest, action)
            f.right(guest, pointer, x + width // 2, y + height // 2)

        def start_search(query):
            if not c.flag(guest, "launcher"):
                pointer.desktop(0, True)
            pointer.desktop(42004, True)
            c.key(guest, "ctrl", "a")
            c.type_text(guest, query)
            pointer.drain()

        t.launch(guest, pointer, "files", 1)
        pointer.desktop(94, True)
        item_menu("Welcome.txt")
        f.menu(guest, pointer, 40009)
        capture("files-open-with")
        capture("files-open-with-remember", 40025)
        capture("files-open-with-editor", 40102)
        pointer.close_app(2, True)

        before = set(f.entries(guest))
        item_menu("Welcome.txt")
        f.menu(guest, pointer, 40010)
        finish_job()
        added = set(f.entries(guest)) - before
        shortcut = next(path for path in added if path.startswith("/Users/Owner/Desktop/") and path.endswith(".link"))
        capture("files-desktop-shortcut-created", 93)
        select(shortcut.rsplit("/", 1)[-1])
        c.key(guest, "ret")
        capture("files-desktop-shortcut-opened")
        pointer.close_app(2, True)

        pointer.desktop(94, True)
        f.create(guest, pointer, "HandbookFolder", True)
        item_menu("HandbookFolder")
        capture("files-pin-folder-menu")
        f.menu(guest, pointer, 43000)
        start_search("handbookfolder")
        capture("start-folder-pin-search")
        c.key(guest, "ret")
        assert f.app(guest)["path"].endswith("/HandbookFolder")
        capture("start-folder-pin-opened")

        start_search("calculator")
        c.key(guest, "shift", "f10")
        capture("start-app-pin-context")
        f.menu(guest, pointer, 42604)
        c.key(guest, "shift", "f10")
        f.menu(guest, pointer, 42704)
        pointer.desktop(42000, True)
        capture("start-app-pinned-both")
        pointer.desktop(42007, True)
        pointer.desktop(42029, True)
        capture("start-manage-pinned-items")


if __name__ == "__main__":
    main()
