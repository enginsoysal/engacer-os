"""Check the installed System Monitor diagnostic against the actual guest outcomes."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import sys

import replay7

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--revision", default="stage13iso")
parser.add_argument("--mutate-probe", action="store_true", help="Substitute a different expected-to-be-contained fault in the disposable Calculator fixture")
args = parser.parse_args()
revision = args.revision
if not re.fullmatch(r"stage13[a-z0-9]{0,8}", revision):
    parser.error("--revision must identify an isolated stage 13 image")
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7", "EngacerOS-M14" + revision.upper()),
                             ("m14stage7", "m14" + revision)))
sys.meta_path.insert(0, replay7.ReplayLoader())
from window144_native import ROOT, c, clone, t, ui
from fixture1 import StoppedDisk, library


def main():
    stage = ROOT / "build/m14-native" / revision
    name = "isolation-diagnostic-mutation" if args.mutate_probe else "isolation-diagnostic-audit"
    output = stage / (name + ".json")
    output.unlink(missing_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    manifest = json.loads(ui.manifest_path12().read_bytes())
    if not baseline["passed"] or baseline["build_id"] != manifest["build_id"]:
        raise RuntimeError("The installed baseline belongs to another build")
    iso = ROOT / "dist" / (ui.IMAGE12 + ".iso")
    if baseline["iso_sha256"] != manifest["artifacts"][iso.name]["sha256"] or baseline["iso_sha256"] != ui.q.digest(iso):
        raise RuntimeError("The installed isolation baseline differs from the verified ISO")
    original = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{revision}-compact"
                / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, original, "isolation-selftest-audit")
    mutation = None
    if args.mutate_probe:
        path = "/Applications/Calculator/program.elf"
        image = ui.s.s.document(disk, path)
        # Compare the probe command before replacing its deliberate UD2 with HLT.
        instruction = bytes.fromhex("83 f9 64 75 04 0f 0b")
        if image.count(instruction) != 1:
            raise RuntimeError("The test fixture's deliberate UD2 branch has changed")
        modified = image.replace(instruction, instruction[:-2] + bytes.fromhex("f4 90"))
        volume = StoppedDisk(disk, library())
        try:
            volume.put(path, modified)
        finally:
            volume.close()
        mutation = dict(original_sha256=hashlib.sha256(image).hexdigest(),
                        mutated_sha256=hashlib.sha256(modified).hexdigest(),
                        expected_exception_vector=13)
    guest = ui.guest(work / "desktop", disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
    ui.s.normal_boot(guest)
    with guest:
        if "M7_DESKTOP_READY build=" + baseline["build_id"] not in guest.log():
            raise RuntimeError("The cloned disk did not boot the verified build")
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "system monitor", 6)
        marker = len(guest.log())
        pointer.desktop(65, True)
        pointer.drain()
        trace = guest.log()[marker:].splitlines()

    events = []
    for line in trace:
        if match := re.search(r"M7_APP_FAULT vector=(0x[0-9a-f]+)", line):
            events.append(("fault", int(match[1], 16)))
        elif match := re.search(r"M7_APP_CONTAINED .*status=(0x[0-9a-f]+)", line):
            events.append(("contained", int(match[1], 16)))
        elif line.startswith("M7_APP_ISOLATION_"):
            events.append(("diagnostic", line))
    expected = [
        ("fault", 6), ("contained", 2), ("contained", 8),
        ("fault", 14), ("contained", 2), ("fault", 14), ("contained", 2),
        ("contained", 2), ("diagnostic", "M7_APP_ISOLATION_PASS"),
    ]
    if args.mutate_probe:
        expected = [("fault", 13), ("contained", 2), ("diagnostic", "M7_APP_ISOLATION_FAILED")]
    report = dict(passed=events == expected, build_id=manifest["build_id"], iso_sha256=baseline["iso_sha256"],
                  source_commit=manifest.get("source_commit"), trace=trace,
                  observed=events, expected=expected, mutation=mutation)
    result = json.dumps(report, indent=2)
    output.write_text(result + "\n", encoding="utf-8")
    print(result)
    if events != expected:
        raise AssertionError((expected, events))


if __name__ == "__main__":
    main()
