"""Capture disk and recovery screens on a disposable two-disk M14.11 guest."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-disk-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-disks")
    utility = ui.q.sparse_disk(work / "utility.img", 512 * 1024**2)
    extra = ["-drive", f"if=none,id=utility,format=raw,file={utility}",
             "-device", "ide-hd,bus=ide.1,drive=utility"]
    captures = {}
    report = dict(build_id=baseline["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=proof["source_sha256"], captures=captures)
    with ui.guest(work / "desktop", disk, media="installed", ready="M7_DESKTOP_READY",
                  resolution=(1920, 1080), ram=512, extra=extra) as guest:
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

        t.launch(guest, pointer, "disk utility", 10)
        capture("system-disk-protected", 12107)
        capture("blank-data-disk", 12100)
        capture("initialize-gpt-review", 12106)
        capture("initialize-refused-without-consent", 12110)
        with utility.open("rb") as stream:
            assert stream.read(1024) == bytes(1024)
        pointer.desktop(12109, True)
        capture("initialized-gpt", 12110)
        with utility.open("rb") as stream:
            stream.seek(512)
            assert stream.read(8) == b"EFI PART"

        capture("create-without-free-space-selected", 12103)
        pointer.desktop(12200, True)
        capture("create-size-and-name", 12103)
        capture("create-partition-review", 12115)
        capture("create-cancelled", 12108)
        pointer.desktop(12103, True)
        pointer.desktop(12115, True)
        pointer.desktop(12109, True)
        capture("data-partition-created", 12110)
        pointer.desktop(12200, True)
        capture("format-options", 12104)
        capture("format-fat32-review", 12116)
        pointer.desktop(12109, True)
        capture("data-partition-formatted", 12110)
        pointer.desktop(12200, True)
        capture("delete-partition-review", 12105)
        capture("delete-cancelled", 12108)
        capture("erase-data-disk-review", 12107)
        capture("erase-cancelled", 12108)

        t.close_all(guest, pointer)
        t.launch(guest, pointer, "recovery", 12)
        capture("repair-boot-review", 12118)
        capture("repair-refused-without-consent", 12110)
        capture("repair-cancelled", 12108)
        capture("previous-system", 12119)


if __name__ == "__main__":
    main()
