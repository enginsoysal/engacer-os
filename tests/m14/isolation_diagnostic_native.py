"""Check the installed System Monitor diagnostic against the actual guest outcomes."""
import argparse
import json
import os
from pathlib import Path
import re
import sys

import replay7

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--revision", choices=("stage13calc", "stage13isolation", "stage13isolationmutation"),
                    default="stage13isolation")
args = parser.parse_args()
revision = args.revision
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
    work, disk, _ = clone(ui, original, "isolation-selftest-audit")
    guest = ui.guest(work / "desktop", disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
    ui.s.normal_boot(guest)
    with guest:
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
    if revision == "stage13isolationmutation":
        expected = [("fault", 3), ("contained", 2), ("diagnostic", "M7_APP_ISOLATION_FAILED")]
    report = dict(passed=events == expected, build_id=manifest["build_id"], iso_sha256=baseline["iso_sha256"],
                  trace=trace, observed=events, expected=expected)
    result = json.dumps(report, indent=2)
    (stage / "isolation-diagnostic-audit.json").write_text(result + "\n", encoding="utf-8")
    print(result)
    if events != expected:
        raise AssertionError((expected, events))


if __name__ == "__main__":
    main()
