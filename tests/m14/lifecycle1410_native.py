"""Native installed two-app lifecycle with a migrated neighboring MSI bundle."""
import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import time
import subprocess
import sys
import traceback

import replay7
from migration1410_native import GENERATION, PRIVATE, ensure, read, registry_effects
from private1410_native import A, B, DLL, PACKAGE
from private1410_build import build

ROOT = Path(__file__).resolve().parents[2]
EXE = A + "/7z.exe"
VERSION = b"26.07.00.0"
MAINTENANCE = A + "/.EngacerMSI/maintenance"
DISK_COUNTERS = ("rd_bytes", "wr_bytes", "rd_operations", "wr_operations", "flush_operations")


def disk_counters(guest):
    disk, = [item for item in guest.qmp("query-blockstats") if item.get("device") == "target"]
    return {key: disk["stats"][key] for key in DISK_COUNTERS}


def main():
    if not __debug__:
        raise RuntimeError("Run this scenario without Python optimization to preserve fixture operations and acceptance checks.")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stage", type=int, choices=(10, 12), default=10)
    parser.add_argument("--image-revision", choices=("stage12final", "stage12metrics", "stage12private"))
    parser.add_argument("--interrupt-maintenance", action="store_true")
    parser.add_argument("--interrupt-removal", action="store_true")
    args = parser.parse_args()
    number = args.stage
    if args.image_revision and number != 12:
        parser.error("--image-revision requires --stage 12")
    stage_name = args.image_revision or f"stage{number}"
    stage = ROOT / "build/m14-native" / stage_name
    replay7.REPLACEMENTS += [("EngacerOS-M14STAGE7", f"EngacerOS-M14{stage_name.upper()}"),
                             ("m14stage7", f"m14{stage_name}")]
    loader = replay7.ReplayLoader()
    sys.meta_path.insert(0, loader)
    try:
        from window144_native import ui, c, f, t, clone, StoppedDisk, task
        from fixture1 import library

        interrupted = args.interrupt_maintenance or args.interrupt_removal
        out = stage / ("verification-metrics" if stage_name == "stage12metrics" else
                       "interrupted-maintenance" if interrupted else "app-lifecycle")
        out.mkdir(parents=True, exist_ok=True)
        c.OUT = out
        meta = json.loads(ui.manifest_path12().read_text())
        base = json.loads((stage / "compact/results.json").read_text())
        assert base["passed"] and base["build_id"] == meta["build_id"]
        home = Path(os.environ["LOCALAPPDATA"])
        blank = home / f"EngineOS/Tests/M6/m141-{stage_name}-compact" / base["owned_fixture"] / "owned.img"
        work, disk, copied = clone(ui, blank, f"m14{number}-lifecycle")
        lib = library(["remove"])
        source = (home / "EngacerOS/Research/M14/0" / PACKAGE).read_bytes()
        package_spec = subprocess.check_output(["pwsh", "-NoProfile", "-File",
            str(Path(__file__).with_name("update1410_package.ps1")),
            str(ROOT / "third_party/7zip/7z2606-x64.msi"), str(out / "update-package")])
        upgrade = json.loads(package_spec)
        update = Path(upgrade["package"])
        update_data = update.read_bytes()
        update_path = "/Users/Owner/Downloads/" + update.name
        download = "/Users/Owner/Downloads/" + PACKAGE
        report = {"passed": False, "build_id": meta["build_id"], "source_commit": meta["source_commit"],
                  "owned_fixture": work.name, "clone": copied, "runs": [],
                  "qemu_target_disk_counters": {},
                  "worker_resources": {}, "staged_storage_at_interruption": {},
                  "update_sha256": hashlib.sha256(update_data).hexdigest(),
                  "expected_updated_exe_sha256": upgrade["image_sha256"],
                  "observer_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest()}

        def start(name):
            boot = ui.guest(work / name, disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
            ui.s.normal_boot(boot)
            return boot

        def front(g):
            pointer = ui.Pointer(g)
            pointer.drain()
            c.key(g, "esc")
            t.close_all(g, pointer)
            t.launch(g, pointer, "windows apps", 19)
            return pointer

        def select(g, pointer, path):
            row = f.entries(g)[path]["index"]
            for _ in range(128):
                if any(control[5] == 55000 + row for control in f.controls(g)):
                    pointer.desktop(55000 + row, True)
                    return
                pointer.desktop(54023, True)
            raise AssertionError("Picker path missing: " + path)

        def review(g, pointer, path):
            pointer.desktop(12013, True)
            assert c.flag(g, "picker12") == 9
            pointer.desktop(54019, True)
            c.key(g, "ctrl", "a")
            c.type_text(g, "/Users/Owner/Downloads")
            c.key(g, "ret")
            pointer.drain()
            select(g, pointer, path)
            pointer.desktop(54011, True)
            assert "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" in task(g, pointer, 12000)

        def inventory(g, pointer, root):
            pointer.desktop(12208, True)
            entries = f.entries(g)
            installed = sorted((item for item in (A, B) if item in entries),
                               key=lambda item: entries[item]["index"])
            pointer.desktop(12200 + installed.index(root), True)

        def sandbox(g, pointer, root):
            inventory(g, pointer, root)
            if root == A:
                # The legacy 7-Zip UI has the built-in console entry point.
                assert "7-Zip" in task(g, pointer, 12005)
            pointer.desktop(12301, True)
            select(g, pointer, root + "/isolation.exe")
            result = task(g, pointer, 54011)
            identity = "A" if root == A else "B"
            assert "M1410_PRIVATE_APP_" + identity + "_PASS" in result, result

        def record_b(volume):
            return {path: (entry.first, hashlib.sha256(read(volume, path)).hexdigest())
                    for entry in volume.volume.entries if entry.kind == 1
                    and (path := entry.path.decode()).startswith(B + "/")}

        def journal_version(blob):
            return blob[752:784].split(bytes(1), 1)[0]

        def save_log(g, label):
            (out / (label + ".log")).write_text(g.log(), encoding="utf-8")
            report["runs"].append(label)

        def record_io(g, label, before):
            after = disk_counters(g)
            report["qemu_target_disk_counters"][label] = {key: after[key] - before[key]
                                                         for key in DISK_COUNTERS}

        def record_worker_resources(g, label):
            address, _ = ui.symbol("info8", installed=True)
            peak_pages, scheduled_quanta = struct.unpack_from("<QQ", ui.memory(g, address, 40), 24)
            report["worker_resources"][label] = {
                "peak_owned_bytes": peak_pages * 4096,
                "scheduled_quanta": scheduled_quanta,
            }

        def complete_maintenance(g, pointer, label):
            before = disk_counters(g)
            peak, samples, next_sample = 0, 0, 0

            def observe(guest):
                nonlocal peak, samples, next_sample
                now = time.monotonic()
                if now < next_sample:
                    return
                next_sample = now + 1
                entries = f.entries(guest)
                allocated = sum((entry["size"] + 4095) // 4096 * 4096
                                for path, entry in entries.items() if entry["kind"] == 1
                                and path.startswith(MAINTENANCE + "/"))
                peak = max(peak, allocated)
                samples += 1

            task(g, pointer, 12003, timeout=600, observe=observe)
            report.setdefault("sampled_peak_staged_storage", {})[label] = {
                "allocated_bytes": peak, "samples": samples, "minimum_interval_seconds": 1,
            }
            record_io(g, label, before)
            record_worker_resources(g, label)

        def interrupt_operation(g, pointer, label, progress, required, absent=()):
            before = disk_counters(g)
            marker = len(g.log())
            pointer.desktop(12003, True, settle=False)
            g.wait(progress, marker, timeout=360)
            g.qmp("stop")
            entries = f.entries(g)
            assert all(path in entries for path in required)
            assert all(path not in entries for path in absent)
            if MAINTENANCE in required:
                assert any(path.startswith(MAINTENANCE + "/") for path in entries)
            staged = [entry["size"] for path, entry in entries.items()
                      if entry["kind"] == 1 and path.startswith(MAINTENANCE + "/")]
            report["staged_storage_at_interruption"][label] = {
                "files": len(staged),
                "logical_bytes": sum(staged),
                "allocated_bytes": sum((size + 4095) // 4096 * 4096 for size in staged),
            }
            record_io(g, label, before)
            record_worker_resources(g, label)
            save_log(g, label)
            try:
                g.qmp("quit")
            except (EOFError, OSError):
                pass

        def interrupt_maintenance(g, pointer, label):
            interrupt_operation(g, pointer, label,
                                "Staging and checking original application files.", (MAINTENANCE,))

        try:
            volume = StoppedDisk(disk, lib)
            try:
                volume.put(download, source)
                volume.put(update_path, update_data)
            finally:
                volume.close()

            with start("install-both") as g:
                p = front(g)
                p.desktop(12001, True)
                install_output = task(g, p, 12003, timeout=600)
                assert "7-Zip" in task(g, p, 12005)
                if stage_name == "stage12metrics":
                    cycles, = re.findall(r"^MSI verification thread cycles: ([0-9]+)$",
                                         install_output, re.MULTILINE)
                    assert int(cycles) > 0 and A + "/product.bin" in f.entries(g)
                    report["scheduled_verification_thread_cycles"] = int(cycles)
                    report["iso_sha256"] = meta["artifacts"][ui.IMAGE12 + ".iso"]["sha256"]
                    report["scope"] = ("MSI finalize, from file verification through registry verification, "
                                       "before publication. Scheduled TSC cycles of the installer thread.")
                    save_log(g, "verify-msi")
                    report["passed"] = True
                    return
                review(g, p, download)
                p.desktop(12001, True)
                task(g, p, 12003, timeout=600)
                assert all(root + "/product.bin" in f.entries(g) for root in (A, B))
                save_log(g, "install-both")

            fixtures = build()
            volume = StoppedDisk(disk, lib)
            try:
                initial = hashlib.sha256(read(volume, EXE)).hexdigest()
                assert initial != upgrade["image_sha256"]
                volume.put("/Users/Owner/Downloads/bundle-test.dll", (fixtures / "A/bundle-test.dll").read_bytes())
                for root, identity in [(A, "A"), (B, "B")]:
                    ensure(volume, root + "/System/System32")
                    volume.put(root + DLL, (fixtures / identity / "bundle-test.dll").read_bytes())
                    volume.put(root + "/isolation.exe", (fixtures / "isolation.exe").read_bytes())
                legacy = {}
                legacy_journal = bytearray(read(volume, B + "/product.bin"))
                legacy_journal[920:928] = bytes(8)
                legacy_journal[72:104] = hashlib.sha256(
                    legacy_journal[:72] + bytes(32) + legacy_journal[104:]).digest()
                volume.put(B + "/product.bin", bytes(legacy_journal))
                owned_files = {entry.path.decode() for entry in volume.volume.entries if entry.kind == 1}
                for suffix, value, before, _ in registry_effects(legacy_journal):
                    if before or not value:
                        continue
                    key_suffix, value_hash = suffix.rsplit("/v", 1)
                    registry_key = PRIVATE + "/" + key_suffix
                    if registry_key in owned_files:
                        current = read(volume, registry_key + "." + value_hash[:29])
                        key = read(volume, registry_key)
                    else:
                        current = read(volume, registry_key + "/v" + value_hash)
                        key = read(volume, registry_key + "/$key")
                    assert current[1552:] == value
                    owner, tail = suffix.split("/", 1)
                    directory = "/Data/Windows/" + owner + "/Registry/" + tail.rsplit("/", 1)[0]
                    ensure(volume, directory)
                    volume.put(directory + "/$key", key)
                    volume.put(directory + "/" + tail.rsplit("/", 1)[1], current)
                    legacy[suffix] = current
                assert legacy
                paths = [e.path.decode() for e in volume.volume.entries if e.kind
                         and (e.path.decode() == PRIVATE or e.path.decode().startswith(PRIVATE + "/"))]
                for path in sorted(paths, key=len, reverse=True):
                    assert lib.v6_remove(ctypes.byref(volume.volume), path.encode()) == 0
                assert lib.v6_remove(ctypes.byref(volume.volume), GENERATION.encode()) == 0
            finally:
                volume.close()

            with start("migrated-baseline") as g:
                p = front(g)
                sandbox(g, p, A)
                sandbox(g, p, B)
                save_log(g, "migrated-baseline")
            volume = StoppedDisk(disk, lib)
            try:
                assert all(read(volume, PRIVATE + "/" + suffix) == record for suffix, record in legacy.items())
                report["installed_private_footprint"] = {
                    root: sum((entry.size + 4095) // 4096 * 4096
                              for entry in volume.volume.entries if entry.kind == 1
                              and entry.path.decode().startswith(root + "/"))
                    for root in (A, B)
                }
                neighbor = record_b(volume)
                before_update = read(volume, A + "/product.bin")
                report["migrated_values"] = len(legacy)
            finally:
                volume.close()

            if args.interrupt_maintenance:
                with start("interrupt-update") as g:
                    p = front(g)
                    review(g, p, update_path)
                    p.desktop(12303, True)
                    interrupt_maintenance(g, p, "interrupt-update")
                volume = StoppedDisk(disk, lib)
                try:
                    assert read(volume, A + "/product.bin") == before_update
                    assert record_b(volume) == neighbor
                finally:
                    volume.close()

            with start("update-a") as g:
                p = front(g)
                review(g, p, update_path)
                p.desktop(12303, True)
                complete_maintenance(g, p, "update-a")
                sandbox(g, p, A)
                sandbox(g, p, B)
                save_log(g, "update-a")
            volume = StoppedDisk(disk, lib)
            try:
                assert record_b(volume) == neighbor
                updated = read(volume, A + "/product.bin")
                assert journal_version(updated) == VERSION
                assert hashlib.sha256(read(volume, EXE)).hexdigest() == upgrade["image_sha256"]
                assert read(volume, A + "/.EngacerMSI/source.msi") == update_data
            finally:
                volume.close()

            with start("update-cold") as g:
                p = front(g)
                sandbox(g, p, A)
                sandbox(g, p, B)
                save_log(g, "update-cold")
            volume = StoppedDisk(disk, lib)
            try:
                assert lib.v6_remove(ctypes.byref(volume.volume), EXE.encode()) == 0
                if args.interrupt_maintenance:
                    for leaf in ("7z.dll", "7zG.exe", "7zFM.exe"):
                        assert lib.v6_remove(ctypes.byref(volume.volume), (A + "/" + leaf).encode()) == 0
            finally:
                volume.close()
            if args.interrupt_maintenance:
                with start("interrupt-repair") as g:
                    p = front(g)
                    inventory(g, p, A)
                    p.desktop(12302, True)
                    interrupt_maintenance(g, p, "interrupt-repair")
                volume = StoppedDisk(disk, lib)
                try:
                    assert read(volume, A + "/product.bin") == updated
                    assert record_b(volume) == neighbor
                finally:
                    volume.close()

            with start("repair-a") as g:
                p = front(g)
                inventory(g, p, A)
                p.desktop(12302, True)
                complete_maintenance(g, p, "repair-a")
                sandbox(g, p, A)
                sandbox(g, p, B)
                assert not any(path == MAINTENANCE or path.startswith(MAINTENANCE + "/")
                               for path in f.entries(g))
                save_log(g, "repair-a")
            volume = StoppedDisk(disk, lib)
            try:
                assert record_b(volume) == neighbor
                assert read(volume, A + "/product.bin") == updated
                assert hashlib.sha256(read(volume, EXE)).hexdigest() == upgrade["image_sha256"]
            finally:
                volume.close()

            if args.interrupt_removal:
                with start("interrupt-remove") as g:
                    p = front(g)
                    inventory(g, p, A)
                    p.desktop(12002, True)
                    interrupt_operation(g, p, "interrupt-remove",
                                        "Removing files and settings recorded for this app.",
                                        (A + "/.EngacerMSI/transaction.bin",), (A + "/product.bin",))
                volume = StoppedDisk(disk, lib)
                try:
                    assert record_b(volume) == neighbor
                finally:
                    volume.close()

            with start("repair-cold-remove-a") as g:
                p = front(g)
                if not args.interrupt_removal:
                    sandbox(g, p, A)
                sandbox(g, p, B)
                inventory(g, p, A)
                p.desktop(12002, True)
                complete_maintenance(g, p, "remove-a")
                assert not any(path == A or path.startswith(A + "/") for path in f.entries(g))
                sandbox(g, p, B)
                save_log(g, "repair-cold-remove-a")
            with start("remove-cold") as g:
                p = front(g)
                sandbox(g, p, B)
                save_log(g, "remove-cold")
            volume = StoppedDisk(disk, lib)
            try:
                assert record_b(volume) == neighbor
                report["neighbor_sha256"] = hashlib.sha256(
                    json.dumps(neighbor, sort_keys=True).encode()).hexdigest()
                report["neighbor_files"] = len(neighbor)
            finally:
                volume.close()
            report["passed"] = True
        except Exception:
            report["error"] = ui.q.clean(traceback.format_exc())
            raise
        finally:
            (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
            print(json.dumps(report, indent=2), flush=True)
    finally:
        sys.meta_path.remove(loader)


if __name__ == "__main__":
    main()
