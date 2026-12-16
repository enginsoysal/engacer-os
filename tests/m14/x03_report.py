"""Recheck X03 observations from the archived serial streams and two reports."""
from pathlib import Path
import copy
import json
import re
import sys


def check(ok, message):
    if not ok:
        raise ValueError(message)


def parse(text):
    rows = []
    for line in text.splitlines():
        if line.startswith("W8_RESOURCES "):
            parts = line.split()
            item = dict(field.split("=", 1) for field in parts[1:])
            rows.append({k: int(v, 16) if v.startswith("0x") else v for k,v in item.items()})
    return rows


def tasks(text):
    started = {}
    results = []
    for r in parse(text):
        check(0 < r["slots"] <= r["slots_peak"] <= r["slots_max"] == 4, "invalid slot counts")
        check(0 < r["pages"] <= r["peak"], "invalid page count")
        check(r["files"] <= r["entries"] <= r["entries_max"] == 1024, "invalid catalog")
        check(r["bytes"] <= r["blocks"]*4096 <= r["data_blocks"]*4096, "invalid disk usage")
        pid = r["pid"]
        if r["event"] == "created":
            check(pid not in started, "PID reuse")
            started[pid] = r
            continue
        start = started[pid]
        check(start["slot"] == r["slot"] and start["command"] == r["command"], "wrong task")
        results.append(dict(pid=pid, command=r["command"], event=r["event"],
                            peak_private_bytes=r["peak"]*4096, max_spaces=r["slots_peak"],
                            file_delta=r["files"]-start["files"], byte_delta=r["bytes"]-start["bytes"],
                            block_delta=r["blocks"]-start["blocks"], snapshot=r))
    return results


def validate(samples, acceptance, probes):
    for k in ("commit", "build_id", "media"):
        check(acceptance[k] == probes[k], "different media")
    for run,text in samples.items():
        check("M7_DESKTOP_READY build="+acceptance["build_id"] in text, run+" build")
        check("KERNEL_PANIC" not in text and "M8_PROCESS_FAULT" not in text, run+" fault")
    groups = {name:tasks(text) for name,text in samples.items()}
    installation = groups["open"]
    check([t["command"] for t in installation] == [1,1,1,3,2], "review and install order")
    check(all(t["file_delta"] == 0 and t["byte_delta"] == 0 for t in installation[:3]), "review wrote files")
    check(installation[-1]["file_delta"] > 0 and installation[-1]["byte_delta"] >= 180290048, "no installed payload")
    high = [int(x) for x in re.findall(r"VirtualAlloc failed: base=(\d+) bytes=4194304 flags=8192 protect=4 error=487", acceptance["install_output"])]
    service = installation[-2]["snapshot"]
    check(len(high)==16 and min(high)>=service["ceiling"]==8589934592, "wrong address diagnosis")
    check(service["high_hints"]>=len(high) and service["first_hint"]==high[0], "runtime count missing")
    check("Server available" in acceptance["cold_http"] and "unused.exe" in acceptance["unused_port"], "service controls")
    check(len(groups["cold"])==3 and "M8_JOB_FAILED code=0x000000000000000c" in samples["cold"], "cold client control")
    check("reason=process_slots_full" in samples["measure"], "slot control missing")
    for name,row in probes["cases"].items():
        end = row["records"][-1]
        check(end in parse(samples["measure"]), "absent serial observation")
        for key in ("files", "entries", "bytes", "blocks"):
            check(row["after"][key]==end[key], key+" mismatched")
        check(row["after"]["slots"]+1 == end["slots"], "leaked slot")
        if name != "slots":
            check(end["high_hints"]==(23 if name=="large" else 1), "lost high hints")
            check(end["next_size"]==4194304 and 0<end["next_base"]<end["ceiling"], "fallback missing")
    small,large = [probes["cases"][name]["records"][-1]["peak"] for name in ("small","large")]
    check(large-small>=1000, "memory measurement insensitive")
    return dict(build_id=acceptance["build_id"], observed_addresses=high, tasks=groups)


def main(root):
    acceptance,probes = [json.loads((root/(s+".json")).read_bytes()) for s in ("acceptance","probes")]
    samples = {k:(root/"traces"/(k+".txt")).read_text() for k in ("open","cold","measure")}
    report = validate(samples,acceptance,probes)
    report["rejected_changes"] = []
    for kind in ("missing slot refusal", "wrong byte count", "lost address evidence", "wrong ISO"):
        altered = dict(samples)
        second = copy.deepcopy(probes)
        first = copy.deepcopy(acceptance)
        if kind == "missing slot refusal":
            altered["measure"] = altered["measure"].replace("reason=process_slots_full", "absent")
        elif kind == "wrong byte count":
            second["cases"]["large"]["after"]["bytes"] += 1
        elif kind == "lost address evidence":
            first["install_output"] = ""
        else:
            first["media"]["EngacerOS-M14LOCAL.iso"]["sha256"] = "0"*64
        try:
            validate(altered,first,second)
        except ValueError as error:
            report["rejected_changes"].append([kind,str(error)])
        else:
            raise AssertionError(kind)
    print(json.dumps(report,indent=2))


if __name__=="__main__":
    main(Path(sys.argv[1]))
