"""Exercise ordinary keyboard input delivered to a native Windows app on M14.13."""
import hashlib
import json
import os
from pathlib import Path
import sys

import replay7

REVISION = "stage13status"
replay7.REPLACEMENTS.extend((
    ("EngacerOS-M14STAGE7", "EngacerOS-M14" + REVISION.upper()),
    ("m14stage7", "m14" + REVISION),
    ("stage6/chords-fixture", REVISION + "/chords-fixture"),
))
sys.meta_path.insert(0, replay7.ReplayLoader())
from chords146_build import build
from original_window_trace4 import wait_for
from window144_native import ROOT, StoppedDisk, c, clone, f, library, output, t, task, ui


def main():
    stage = ROOT / "build/m14-native" / REVISION
    out = stage / "keyboard"
    out.mkdir(parents=True, exist_ok=True)
    c.OUT = out
    manifest = json.loads(ui.manifest_path12().read_bytes())
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == manifest["build_id"]
    source = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{REVISION}-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, source, "m1413-keyboard")
    fixture = build()

    def boot(name):
        guest = ui.guest(work / name, disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(guest)
        return guest

    def desktop(guest):
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "windows apps", 19)
        return pointer

    with boot("install-product") as guest:
        pointer = desktop(guest)
        pointer.desktop(12001, True)
        task(guest, pointer, 12003)

    volume = StoppedDisk(disk, library())
    try:
        volume.put("/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}/7zFM.exe",
                   fixture.read_bytes())
    finally:
        volume.close()

    with boot("keyboard") as guest:
        pointer = desktop(guest)
        task(guest, pointer, 12005)
        before = f.stats(guest)[0]
        marker = len(guest.log())
        pointer.desktop(12100, True, settle=False)
        guest.wait("M8_CPL3_CREATED", marker)
        wait_for(guest, lambda: "M146_CHORD_READY" in output(guest))
        keys = (
            ("c", "C"), ("h", "H"), ("i", "I"), ("j", "J"),
            ("backspace", "BACKSPACE"), ("tab", "TAB"), ("ret", "ENTER"),
        )
        for key, name in keys:
            c.key(guest, "ctrl", key)
            wait_for(guest, lambda: f"M146_CHORD_{name}\n" in output(guest))
        guest.wait("M8_JOB_DONE", marker)
        pointer.drain()
        assert "M146_CHORD_IDENTITY_PASS" in output(guest)
        retained_pages = f.stats(guest)[0] - before
        assert retained_pages == 0
        assert ui.integer(guest, "ui_resident144", True) == 0
        (out / "serial.log").write_text(guest.log()[marker:], encoding="utf-8")
        (out / "caller-output.txt").write_text(output(guest), encoding="utf-8")

    report = dict(passed=True, build_id=manifest["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=hashlib.sha256(fixture.read_bytes()).hexdigest(),
                  control_chords=[name for _, name in keys], retained_pages=retained_pages)
    (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
