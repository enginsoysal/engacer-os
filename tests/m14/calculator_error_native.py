"""Exercise Calculator error persistence and recovery on an installed QEMU guest."""
import argparse
import json
import os
from pathlib import Path
import struct
import sys

import replay7

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--revision", choices=("stage12private", "stage13calc"), default="stage13calc")
revision = parser.parse_args().revision
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7", "EngacerOS-M14" + revision.upper()),
                             ("m14stage7", "m14" + revision)))
sys.meta_path.insert(0, replay7.ReplayLoader())
from window144_native import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native" / revision
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    manifest = json.loads(ui.manifest_path12().read_bytes())
    if not baseline["passed"] or baseline["build_id"] != manifest["build_id"]:
        raise RuntimeError("The installed baseline belongs to another build")
    original = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{revision}-compact"
                / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, original, "calculator-error-audit")
    out = stage / "calculator-error-audit"
    out.mkdir(exist_ok=True)
    view = ui.guest(work / "desktop", disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
    ui.s.normal_boot(view)
    with view as guest:
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "calculator", 4)
        slot = next(row["slot"] for row in t.records(guest) if row["app"] == 4)
        address, size = ui.symbol("apps", installed=True)
        address += slot * (size // 8)

        def observe():
            raw = ui.memory(guest, address, 8232)
            length, _, _, error = struct.unpack_from("<4I", raw, 8192)
            if length >= 8192:
                raise RuntimeError(f"Unbounded Calculator display length: {length}")
            return {"text": raw[:length].decode("ascii"), "error": error}

        c.type_text(guest, "1")
        pointer.desktop(13018, True)
        c.type_text(guest, "2.1234567")
        pointer.drain()
        initial = observe()
        pointer.desktop(13017, True)
        after_equals = observe()
        if not initial["error"] or after_equals != initial:
            raise AssertionError((initial, after_equals))
        ui.raw_shot(guest, out, "invalid", True)
        pointer.desktop(13009, True)
        pointer.desktop(13017, True)
        recovered = observe()
        if recovered != {"text": "3.123456", "error": 0}:
            raise AssertionError(recovered)
        ui.raw_shot(guest, out, "recovered", True)
    report = dict(passed=True, build_id=manifest["build_id"], iso_sha256=baseline["iso_sha256"],
                  invalid_input=initial, after_equals=after_equals, recovered=recovered)
    (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
