"""Verify scheduler callback order in the disposable native APC test image."""
import json
from pathlib import Path
import re
import sys


def verify(report):
    if (report["native_exit"] != 0 or not report["entry_dispatch_observed"] or
            "M14_CRITICAL_REGION_USER_APC_PASS" not in report["native_output"]):
        raise ValueError("The native APC probe failed")

    events = {}
    pattern = r"M1411_APC audit-(enter|leave|normal|special) (0x[0-9a-f]+)(?: depth=(0x[0-9a-f]+))?"
    for line in report["trace"]:
        match = re.fullmatch(pattern, line)
        if match:
            name, thread, depth = match.groups()
            events.setdefault(thread, []).append((name, int(depth, 16) if depth else None))

    expected_depths = [[1, 2, 1, 0], [1, 0]]
    if len(events) != len(expected_depths):
        raise ValueError(f"Unexpected number of kernel APC target threads: {events}")
    for sequence, expected in zip(events.values(), expected_depths, strict=True):
        transitions = [depth for _, depth in sequence if depth is not None]
        if transitions != expected:
            raise ValueError(f"Unexpected critical-region transitions: {sequence}")
        depth = 0
        callbacks = []
        for name, new_depth in sequence:
            if new_depth is not None:
                depth = new_depth
            else:
                callbacks.append((name, depth))
        if (len(callbacks) != 2 or callbacks[0][0] != "special" or callbacks[0][1] == 0
                or callbacks[1] != ("normal", 0)):
            raise ValueError(f"Unexpected kernel APC sequence: {sequence}")
    return {"passed": True, "iso_sha256": report["iso_sha256"], "thread_events": events}


if __name__ == "__main__":
    print(json.dumps(verify(json.loads(Path(sys.argv[1]).read_bytes())), indent=2))
