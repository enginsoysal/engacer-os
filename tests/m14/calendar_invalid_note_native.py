"""Verify Calendar clears the previous day's editor when the target is invalid."""
import argparse
import json
import os
from pathlib import Path
import re
import struct

import sys

import replay7

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--revision", choices=("stage13calc", "stage13calendar", "stage13iso"), default="stage13iso")
revision = parser.parse_args().revision
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7", "EngacerOS-M14" + revision.upper()),
                             ("m14stage7", "m14" + revision)))
sys.meta_path.insert(0, replay7.ReplayLoader())
from window144_native import ROOT, c, clone, t, ui
from fixture1 import StoppedDisk, library


def main():
    stage = ROOT / "build/m14-native" / revision
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    manifest = json.loads(ui.manifest_path12().read_bytes())
    if not baseline["passed"] or baseline["build_id"] != manifest["build_id"]:
        raise RuntimeError("The installed baseline belongs to another build")
    original = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{revision}-compact"
                / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, original, "calendar-invalid-note")

    def launch(label):
        guest = ui.guest(work / label, disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(guest)
        return guest

    def calendar(guest):
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "calendar", 9)
        slot = next(row["slot"] for row in t.records(guest) if row["app"] == 9)
        base, size = ui.symbol("apps", installed=True)
        return pointer, base + slot * (size // 8), size // 8

    with launch("discover-date") as guest:
        _, address, size = calendar(guest)
        state = ui.memory(guest, address, size)
        match = re.search(rb"(/Users/[^/\x00]+/AppData/Calendar/\d{4}-\d{2}-)\d{2}\.txt\x00", state)
        if not match:
            raise RuntimeError("Calendar note path is absent")
        prefix = match[1].decode("ascii")

    source = b"previous day only"
    invalid = b"invalid UTF-8: \xff"
    volume = StoppedDisk(disk, library())
    try:
        volume.put(prefix + "03.txt", source)
        volume.put(prefix + "04.txt", invalid)
    finally:
        volume.close()

    with launch("verify-invalid-note") as guest:
        pointer, address, size = calendar(guest)

        def observe():
            raw = ui.memory(guest, address, size)
            length, _, dirty = struct.unpack_from("<3I", raw, 8192)
            if length >= 8192:
                raise RuntimeError(f"Unbounded Calendar note length: {length}")
            return raw[:length], dirty, b"This day's note could not be read" in raw

        pointer.desktop(10103, True)
        before = observe()
        if before != (source, 0, False):
            raise AssertionError(before)
        pointer.desktop(10104, True)
        failed_load = observe()
        c.type_text(guest, "new")
        pointer.drain()
        edited = observe()
        c.key(guest, "ctrl", "s")
        pointer.drain()
        if (failed_load != (b"", 0, True) or edited[:2] != (b"new", 1)
                or observe()[:2] != (b"new", 1)):
            raise AssertionError((failed_load, edited, observe()))

    if ui.s.s.document(disk, prefix + "04.txt") != invalid:
        raise AssertionError("Saving over an unreadable note changed its original bytes")
    report = dict(passed=True, build_id=manifest["build_id"], iso_sha256=baseline["iso_sha256"],
                  note_prefix=prefix, valid_note=source.decode(), unreadable_note=invalid.hex(),
                  invalid_load_empty=True, previous_text_absent=True, original_bytes_unchanged=True)
    (stage / "calendar-invalid-note.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
