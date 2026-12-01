"""Verify native MSI interruption and guided rollback on installed media."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import sys

import replay7

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stage", type=int, choices=(11, 12), default=11)
    number = parser.parse_args().stage
    image = f"EngacerOS-M14STAGE{number}"
    replay7.REPLACEMENTS.append(("EngacerOS-M14STAGE2", image))
    sys.meta_path.insert(0, replay7.ReplayLoader())
    from inspect_native2 import c, clone, t, ui

    stage = ROOT / f"build/m14-native/stage{number}"
    target = stage / "handbook-interrupted-msi-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    manifest = json.loads(ui.manifest_path12().read_bytes())
    assert baseline["passed"] and baseline["build_id"] == manifest["build_id"]
    assert baseline["iso_sha256"] == manifest["artifacts"][image + ".iso"]["sha256"]
    if number == 11:
        accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
        assert baseline["build_id"] == accepted["build_id"]
        assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-stage{number}-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, f"m14{number}-handbook-interrupted-msi")
    captures = {}
    report = dict(build_id=baseline["build_id"], iso_sha256=baseline["iso_sha256"],
                  source_commit=manifest["source_commit"],
                  fixture_sha256=proof["source_sha256"], captures=captures)

    def capture(guest, name, installed=False):
        guest.qmp("stop")
        try:
            ui.raw_shot(guest, target, name, installed)
        finally:
            guest.qmp("cont")
        path = target / (name + ".png")
        captures[name] = dict(screenshot=path.name, sha256=hashlib.sha256(path.read_bytes()).hexdigest())
        print(f"Captured {name}", flush=True)


    product = "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"
    path = "/Users/Owner/Documents/Welcome.txt"
    original = ui.s.s.document(disk, path)

    def start(name):
        boot = ui.guest(work / name, disk, media="installed", ready="M7_DESKTOP_READY")
        ui.s.normal_boot(boot)
        return boot

    def front(guest):
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "windows apps", 19)
        return pointer

    with start("interrupt") as guest:
        pointer = front(guest)
        pointer.desktop(12001, True)
        marker = len(guest.log())
        pointer.desktop(12003, True, settle=False)
        guest.wait("Verifying installed application ownership.", marker, timeout=240)
        guest.qmp("stop")
        entries = t.f.entries(guest)
        assert product + "/.EngacerMSI/transaction.bin" in entries
        assert product + "/product.bin" not in entries
        ui.raw_shot(guest, target, "windows-msi-before-interruption", True)
        screenshot = target / "windows-msi-before-interruption.png"
        captures[screenshot.stem] = dict(screenshot=screenshot.name,
                                          sha256=hashlib.sha256(screenshot.read_bytes()).hexdigest())
        try:
            guest.qmp("quit")
        except (EOFError, OSError):
            pass

    with start("recover") as guest:
        pointer = front(guest)
        pointer.desktop(12208, True)
        capture(guest, "windows-msi-interrupted-inventory", True)
        pointer.desktop(12200, True)
        capture(guest, "windows-msi-recovery-offered", True)
        pointer.desktop(12002, True)
        capture(guest, "windows-msi-recovery-review", True)
        marker = len(guest.log())
        pointer.desktop(12003, True)
        guest.wait("M8_JOB_DONE code=0x0000000000000000", marker, timeout=240)
        pointer.drain()
        capture(guest, "windows-msi-recovery-complete", True)
        assert not any(key.startswith(product + "/") for key in t.f.entries(guest))

    assert ui.s.s.document(disk, path) == original
    report.update(passed=True, preserved_document_sha256=hashlib.sha256(original).hexdigest())
    (target / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
