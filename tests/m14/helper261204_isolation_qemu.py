"""Run App B's positive control before App A's defensive isolation check."""
import hashlib
import json
import os
import sys
from pathlib import Path
from helper261204_pair_qemu import B
from helper261204_baseline_qemu import (
    A, ROOT, StoppedDisk, clone, files, front, library, task, ui, choose_file,
)
from generation1410_probe_build import build


def main():
    release = "R261204" in ui.IMAGE12
    base = ROOT / "evidence/2612/04"
    pair = json.loads((base / ("release-app-pair" if release else "app-pair") / "results.json").read_text())
    assert pair["passed"]
    name = pair["fixture"]
    assert len(name) == 32 and all(ch in "0123456789abcdef" for ch in name)
    disk_root = Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m2612-04-app-pair"
    work, disk, clone_receipt = clone(ui, disk_root / name / "owned.img", "m2612-04-isolation")
    negative = "--wrong-generation-control" in sys.argv[1:]
    mode = "wrong-generation-control" if negative else "helper-isolation"
    out = base / ("release-" + mode if release else mode)
    out.mkdir(parents=True, exist_ok=True)
    source = ROOT / "tests/m14/helper261204_probe.c"
    probes = {root: build(work / label, True, source, flags).read_bytes()
              for root, label, flags in ((A, "app-a", ("-DHELPER_BAD_GENERATION_CONTROL",) if negative else ()), (B, "app-b", ("-DHELPER_CONTROL_B",)))}
    volume = StoppedDisk(disk, library())
    try:
        for root, first in ((A, b"h"), (B, b"B")):
            volume.put(root + "/helper261204.exe", probes[root])
            volume.put(root + "/helper-owner-data.bin", first + b"eld across install generation")
    finally:
        volume.close()
    guest = ui.guest(work / "both", disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
    ui.s.normal_boot(guest)
    result = dict(passed=False, build_id=pair["build_id"], fixture=work.name, clone=clone_receipt,
                  probe_sha256={k: hashlib.sha256(v).hexdigest() for k, v in probes.items()}, runs=[])
    try:
        with guest as g:
            assert "M7_DESKTOP_READY build=" + pair["build_id"] in g.log()
            p = ui.Pointer(g)
            for root in ((A,) if negative else (B, A)):
                front(g, p)
                p.desktop(12208, True)
                entries = files.entries(g)
                roots = sorted((A, B), key=lambda path: entries[path]["index"])
                p.desktop(12200 + roots.index(root), True)
                p.desktop(12301, True)
                choose_file(g, p, root + "/helper261204.exe")
                start = len(g.log())
                try:
                    output = task(g, p, 54011)
                except AssertionError:
                    if not negative:
                        raise
                    tail = g.log()[start:]
                    assert "M142_ROOT_EXIT" in tail and "code=0x0000000000000055" in tail, tail
                    assert "M142_CHILD_CREATED" not in tail, tail
                    result["expected_root_exit_code"] = 85
                    break
                assert not negative, "A wrong expected generation must fail"
                exits = [line for line in g.log()[start:].splitlines() if "M142_CHILD_EXIT" in line]
                result["runs"].append(dict(root=root, output=output, child_exits=exits))
                assert len(exits) == 1 and exits[0].endswith("code=0x0000000000000000"), exits
                assert "M2612_04_HELPER_ACCESS_VERIFIED" in output, output
            result["passed"] = True
    finally:
        (out / "serial.log").write_text(guest.log(), encoding="utf-8")
        (out / "results.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
