"""Capture successful native format, delete and erase on a disposable two-disk M14.11 guest."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-disk-completion"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-disk-completion")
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


        def apply(expected="Disk operation completed"):
            pointer.desktop(12109, True)
            pointer.desktop(12110, True)
            if expected:
                assert expected in t.f.app(guest)["notice"], t.f.app(guest)["notice"]

        t.launch(guest, pointer, "disk utility", 10)
        pointer.desktop(12100, True)
        pointer.desktop(12106, True)
        apply()
        pointer.desktop(12200, True)
        pointer.desktop(12103, True)
        pointer.desktop(12115, True)
        apply()

        pointer.desktop(12200, True)
        pointer.desktop(12104, True)
        capture("disk-native-format-review", 12117)
        apply(expected=None)
        result = t.f.app(guest)["notice"]
        print("Native format result:", result, flush=True)
        capture("disk-native-format-result")

        pointer.desktop(12200, True)
        pointer.desktop(12105, True)
        apply()
        capture("disk-delete-complete")
        with utility.open("rb") as stream:
            stream.seek(1024)
            assert stream.read(128) == bytes(128)

        pointer.desktop(12107, True)
        apply()
        capture("disk-erase-complete")
        with utility.open("rb") as stream:
            assert stream.read(1024) == bytes(1024)


if __name__ == "__main__":
    main()
