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
    parser.add_argument("--image-revision", choices=("stage12private",))
    parser.add_argument("--with-neighbor", action="store_true",
                        help="Reuse a same-build A/B lifecycle disk with only app B installed")
    args = parser.parse_args()
    number = args.stage
    if args.image_revision and number != 12:
        parser.error("--image-revision requires --stage 12")
    revision = args.image_revision or f"stage{number}"
    image = "EngacerOS-M14" + revision.upper()
    replay7.REPLACEMENTS.append(("EngacerOS-M14STAGE2", image))
    sys.meta_path.insert(0, replay7.ReplayLoader())
    from apps_native2 import c, clone, t, ui, task

    stage = ROOT / f"build/m14-native/{revision}"
    target = stage / "handbook-interrupted-msi-captures"
    if args.with_neighbor:
        target = stage / "interrupted-msi-with-neighbor"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    manifest = json.loads(ui.manifest_path12().read_bytes())
    assert baseline["passed"] and baseline["build_id"] == manifest["build_id"]
    assert baseline["iso_sha256"] == manifest["artifacts"][image + ".iso"]["sha256"]
    if number == 11:
        accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
        assert baseline["build_id"] == accepted["build_id"]
        assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{revision}-compact"
              / baseline["owned_fixture"] / "owned.img")
    neighbor = None
    if args.with_neighbor:
        from private1410_native import B
        lifecycle_dir = "interrupted-maintenance" if args.image_revision else "app-lifecycle"
        lifecycle = json.loads((stage / lifecycle_dir / "results.json").read_bytes())
        assert lifecycle["passed"] and lifecycle["build_id"] == manifest["build_id"]
        source = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m14{number}-lifecycle"
                  / lifecycle["owned_fixture"] / "owned.img")
        neighbor = B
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

    def neighbor_inventory():
        from fixture1 import library, StoppedDisk
        from migration1410_native import read
        volume = StoppedDisk(disk, library())
        try:
            return {path: (entry.first, hashlib.sha256(read(volume, path)).hexdigest())
                    for entry in volume.volume.entries if entry.kind == 1
                    and (path := entry.path.decode()).startswith(neighbor + "/")}
        finally:
            volume.close()

    if neighbor:
        original_neighbor = neighbor_inventory()
        assert neighbor + "/product.bin" in original_neighbor
        assert neighbor + "/isolation.exe" in original_neighbor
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
        row = 12200
        if neighbor:
            entries = t.f.entries(guest)
            roots = sorted((product, neighbor), key=lambda root: entries[root]["index"])
            row += roots.index(product)
        pointer.desktop(row, True)
        capture(guest, "windows-msi-recovery-offered", True)
        pointer.desktop(12002, True)
        capture(guest, "windows-msi-recovery-review", True)
        marker = len(guest.log())
        pointer.desktop(12003, True)
        guest.wait("M8_JOB_DONE code=0x0000000000000000", marker, timeout=240)
        pointer.drain()
        capture(guest, "windows-msi-recovery-complete", True)
        assert not any(key.startswith(product + "/") for key in t.f.entries(guest))

    if neighbor:
        assert neighbor_inventory() == original_neighbor
        with start("neighbor-activation") as guest:
            pointer = front(guest)
            pointer.desktop(12208, True)
            pointer.desktop(12200, True)
            pointer.desktop(12301, True)
            file_index = t.f.entries(guest)[neighbor + "/isolation.exe"]["index"]
            for _ in range(128):
                if any(control[5] == 55000 + file_index for control in t.f.controls(guest)):
                    pointer.desktop(55000 + file_index, True)
                    break
                pointer.desktop(54023, True)
            else:
                raise AssertionError("Neighbor executable missing from picker")
            assert "M1410_PRIVATE_APP_B_PASS" in task(guest, pointer, 54011)
        assert neighbor_inventory() == original_neighbor
        report.update(neighbor_files=len(original_neighbor), neighbor_activated=True,
                      neighbor_inventory_sha256=hashlib.sha256(
                          json.dumps(original_neighbor, sort_keys=True).encode()).hexdigest())

    assert ui.s.s.document(disk, path) == original
    report.update(passed=True, preserved_document_sha256=hashlib.sha256(original).hexdigest())
    (target / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
