"""X03. Run with the stock checkout as cwd, the release test driver outside it."""
from functools import partial
import hashlib
import json
import os
from pathlib import Path
import struct
import sys
import time

os.environ["X02"] = os.environ["X03"]
os.environ["X02_MSI"] = os.environ["X03_MSI"]
import x02 as base
from x02 import app, build, choose_file, files, front, media, out, require, task, ui, verify

driver = Path(__file__).resolve().with_name("x03_probe.c")


def read_usage(text):
    rows = []
    for line in text.splitlines():
        if line.startswith("W8_RESOURCES "):
            fields = dict(pair.split("=", 1) for pair in line.split()[1:])
            rows.append({k: v if k == "event" else int(v, 16) for k, v in fields.items()})
    return rows


def observe(g):
    # Independent QEMU reads of the actual live slot table and volume catalog.
    raw = ui.memory(g, ui.symbol("spaces142", 32, True)[0], 32)
    entries = files.entries(g)
    sizes = [f["size"] for f in entries.values() if f["kind"] == 1]
    return dict(slots=sum(bool(x) for x in struct.unpack("<4Q", raw)), entries=len(entries),
                files=len(sizes), bytes=sum(sizes), blocks=sum((n+4095)//4096 for n in sizes))


def compare(row, obs):
    for k in ("entries", "files", "bytes", "blocks"):
        require(row[k] == obs[k], f"{k} differs {row[k]} vs {obs[k]}")
    require(row["slots"] == obs["slots"] + 1, "wrong exit occupancy")


def probes():
    base.work = Path((out / "work").read_text())
    base.disk = base.work / "owned.img"
    acceptance = json.loads((out / "acceptance.json").read_bytes())
    require(all(acceptance[k] == v for k,v in media.items()), "Wrong ISO")
    cases = {"small": ["-DHINTS=1", "-DTOUCH=1"], "large": ["-DHINTS=23", "-DTOUCH=1024"],
             "slots": ["-DCHILDREN"]}
    report = dict(media, cases={})
    for name, flags in cases.items():
        binary = build(out, source=driver, extra_flags=flags,
                       kernel_exports=["VirtualAlloc", "VirtualFree"]).read_bytes()
        base.stage(app + "/" + name + ".exe", binary)
        report["cases"][name] = dict(flags=flags, sha256=hashlib.sha256(binary).hexdigest())
    with base.boot("measure-" + str(time.time_ns())) as g:
        report["boot"] = base.ready(g)
        g.wait(base.running, 0, 300)
        p = ui.Pointer(g)
        g.background_service = p.background_service = True
        p.desktop = partial(p.desktop, settle=False)
        for name in cases:
            front(g, p)
            p.desktop(12208, True)
            p.desktop(12200, True)
            p.desktop(12301, True)
            choose_file(g, p, app + "/" + name + ".exe")
            time.sleep(.3)
            row = report["cases"][name]
            row["before"] = observe(g)
            at = len(g.log())
            try:
                row["output"] = task(g, p, 54011, timeout=180)
            finally:
                log = g.log()[at:]
                row["records"] = read_usage(log)
                row["failures"] = [s for s in log.splitlines() if s.startswith("W8_RESOURCE_FAILURE")]
                print(name, log[-1000:], flush=True)
                (out / "progress.json").write_text(json.dumps(report, indent=2))
            row["after"] = observe(g)
            end = row["records"][-1]
            require(end["event"] == "exit" and end["slot"] == 0, str(end))
            compare(end, row["after"])
            require(row["before"]["slots"] == row["after"]["slots"] == 1, "slot leak")
            if name == "slots":
                require(end["slots_peak"] == 4 and "reason=process_slots_full" in log, log[-900:])
                require(log.count("M142_CHILD_CREATED") == log.count("M142_CHILD_EXIT") == 2, "children")
            else:
                require("verified reserve" in row["output"], "no memory readback")
                require(end["high_hints"] == (1 if name == "small" else 23), str(end))
                require(end["first_hint"] == end["ceiling"] and
                        0 < end["next_base"] < end["ceiling"] and end["next_size"] == 4194304, str(end))
                require(row["output"].count("VirtualAlloc failed:") == min(16,end["high_hints"]), "text cap")
        base.shot(g, out, "probe")
    delta = report["cases"]["large"]["records"][-1]["peak"] - report["cases"]["small"]["records"][-1]["peak"]
    require(delta >= 1000, f"peak difference {delta} pages")
    report["peak_difference_pages"] = delta
    require(media == verify(), "Media changed")
    (out / "probes.json").write_bytes((json.dumps(report, indent=2)+"\n").encode())


if __name__ == "__main__":
    if sys.argv[1] == "probe":
        probes()
    else:
        base.run(sys.argv[1], "x03")
