"""Verify scheduler callback order in the disposable native APC test image."""
import argparse
import json
from pathlib import Path
import re


def verify(report, require_blocked=False):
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
    result = {"passed": True, "iso_sha256": report["iso_sha256"], "thread_events": events}
    if require_blocked:
        waiter = next(thread for thread, sequence in events.items() if len(sequence) == 4)
        endpoint = f"M1411_APC audit-blocked-special {waiter} state=0x0000000000000006"
        leave = f"M1411_APC audit-leave {waiter} depth=0x0000000000000000"
        trace = report["trace"]
        queue = [
            index for index, line in enumerate(trace)
            if line.startswith("M1411_APC queue ") and f"tid={waiter} " in line
            and "state=0x0000000000000006 alertable=0x0000000000000001" in line
        ]
        if (len(queue) != 1 or trace.count(endpoint) != 1 or
                not queue[0] < trace.index(endpoint) < trace.index(leave)):
            raise ValueError(f"No special kernel APC delivered during the blocked wait for {waiter}")
        result["blocked_special_thread"] = waiter
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("report", type=Path)
    parser.add_argument("--require-blocked", action="store_true")
    args = parser.parse_args()
    print(json.dumps(verify(json.loads(args.report.read_bytes()), args.require_blocked), indent=2))
