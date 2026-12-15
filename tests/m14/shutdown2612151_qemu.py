import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import time

parser = argparse.ArgumentParser(description="Exercise the real ACPI power action on owned disks.")
parser.add_argument("--baseline-disk", type=Path, help="Reuse an owned 2612.15 chain-test disk.")
parser.add_argument("--diagnostic", action="store_true", help="Qualify the 2612.16.1 diagnostic candidate.")
parser.add_argument("--revision", default="diag", help="2612.16.1 diagnostic build suffix")
args = parser.parse_args()
assert args.revision.isascii() and args.revision.isalnum()
if args.diagnostic:
    assert not args.baseline_disk
    os.environ["ENGACER12_IMAGE"] = "EngacerOS-M14R2612161" + args.revision.upper()
else:
    os.environ["ENGACER12_IMAGE"] = "EngacerOS-M14R261215" if args.baseline_disk else "EngacerOS-M14R2612151"

from dll261205_qemu import ROOT, install_system, ui

MASKED_CPU = "qemu64,hypervisor=off,tcg-cpuid=off"
CONFIRMED = "M11_USER_SHUTDOWN_CONFIRMED"
READY = "M11_POWER_S5_PROVIDER_READY"


def value(guest, name):
    address, size = ui.symbol(name, installed=True)
    return int.from_bytes(ui.memory(guest, address, size), "little")


def action_point(guest, action):
    count = value(guest, "control_count")
    address, _ = ui.symbol("controls", 65536, installed=True)
    raw = ui.memory(guest, address, count * 32)
    x, y, w, h, _, _ = next(row for row in struct.iter_unpack("<iiiiQI4x", raw) if row[5] == action)
    scale = value(guest, "scale73")
    return (x + w // 2) * scale // 2, (y + h // 2) * scale // 2


def shutdown_item(guest, pointer):
    pointer.desktop(0, True)
    pointer.desktop(42019, True)
    count = value(guest, "file_menu_count11")
    address, _ = ui.symbol("file_menu_items11", installed=True)
    menu = ui.memory(guest, address, count * 16)
    item, = [(index, enabled) for index in range(count)
             for command, enabled in [struct.unpack_from("<II", menu, index * 16 + 8)]
             if command == 42021]
    return item


def exercise(work, disk, out, build_id, phase, masked, supported):
    boot = ui.guest(work / phase, disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
    ui.s.normal_boot(boot)
    if masked:
        boot.args.extend(["-cpu", MASKED_CPU])
    report = {"phase": phase, "masked_cpuid": masked}
    try:
        with boot as guest:
            assert "M7_DESKTOP_READY build=" + build_id in guest.log()
            if masked:
                cpu = guest.qmp("query-cpus-fast")[0]["qom-path"]
                flags = {prop: guest.qmp("qom-get", {"path": cpu, "property": prop})
                         for prop in ("hypervisor", "tcg-cpuid")}
                assert flags == {"hypervisor": False, "tcg-cpuid": False}, flags
                report["cpu_properties"] = flags
            pointer = ui.Pointer(guest)
            pointer.drain()
            assert bool(value(guest, "start_power_shutdown11")) == supported
            assert (READY in guest.log()) == supported
            row, enabled = shutdown_item(guest, pointer)
            assert bool(enabled) == supported
            if not supported:
                assert guest.process.poll() is None and CONFIRMED not in guest.log()
                report["shutdown_disabled"] = True
                return report

            pointer.desktop(32000 + row, True)
            assert value(guest, "start_confirm11") == 2
            pointer.desktop(42022, True)
            assert not value(guest, "start_confirm11")
            time.sleep(1)
            assert guest.process.poll() is None and CONFIRMED not in guest.log()
            report["cancel_kept_session_alive"] = True

            # Cancel leaves the Start menu open. Reopen its Power submenu.
            pointer.desktop(42019, True)
            pointer.desktop(32000 + row, True)
            assert value(guest, "start_confirm11") == 2
            pointer.move(*action_point(guest, 42023))
            pointer.drain()
            pointer.down(True)
            pointer.drain()
            pointer.down(False)
            # Check process exit before context teardown can send QMP quit.
            assert guest.process.wait(timeout=30) == 0
            assert CONFIRMED in guest.log()
            report["qemu_exit_code"] = 0
            report["power_off_before_harness_teardown"] = True
            return report
    finally:
        (out / (phase + ".log")).write_text(boot.log(), encoding="utf-8")


def main():
    manifest = json.loads(ui.manifest_path12().read_text())
    iso_sha = hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
    assert manifest["artifacts"][ui.IMAGE12 + ".iso"]["sha256"] == iso_sha
    work = ui.q.new_work("m2612-15-1-shutdown")
    out = ROOT / "build/m14-native" / ("2612-16-1" if args.diagnostic else "2612-15-1") / ui.IMAGE12
    out.mkdir(parents=True, exist_ok=True)
    report = dict(passed=False, build_id=manifest["build_id"], source_commit=manifest["source_commit"],
                  iso_sha256=iso_sha, phases=[])
    try:
        if args.baseline_disk:
            disk = args.baseline_disk.resolve()
            base = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m2612-15-chain").resolve()
            assert disk.is_relative_to(base) and disk.name == "owned.img" and disk.is_file()
            install = (disk.parent / "install" / "serial.log").read_text(encoding="utf-8")
            assert "M6_INSTALL_PASS" in install and "M7_DESKTOP_READY build=" + manifest["build_id"] in install
            report["phases"].append(exercise(work, disk, out, manifest["build_id"],
                                             "old-masked", masked=True, supported=False))
        else:
            assert manifest["build_revision"] == ("r2612161" + args.revision.lower() if args.diagnostic else "r2612151")
            disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
            install_system(work, disk, out)
            assert "M7_DESKTOP_READY build=" + manifest["build_id"] in (out / "install.log").read_text()
            for phase, masked in (("normal", False), ("masked", True)):
                report["phases"].append(exercise(work, disk, out, manifest["build_id"],
                                                 phase, masked=masked, supported=True))
            restart = ui.guest(work / "disk-readback", disk, media="installed",
                               ready="M7_DESKTOP_READY", ram=128)
            ui.s.normal_boot(restart)
            with restart as guest:
                assert "M7_DESKTOP_READY build=" + manifest["build_id"] in guest.log()
                (out / "disk-readback.log").write_text(guest.log(), encoding="utf-8")
            report["disk_start_after_power_off"] = True
            usb = ROOT / "dist" / (ui.IMAGE12 + "-usb.img")
            usb_sha = hashlib.sha256(usb.read_bytes()).hexdigest()
            assert manifest["artifacts"][usb.name]["sha256"] == usb_sha
            usb_disk = ui.q.sparse_disk(work / "usb-owned.img", 2 * 1024**3)
            with ui.guest(work / "usb-wizard", usb_disk, media="usb", ready="M6_WIZARD_READY",
                          ram=128, resolution=(1280, 800)) as guest:
                assert "M6_WIZARD_READY" in guest.log()
                (out / "usb-wizard.log").write_text(guest.log(), encoding="utf-8")
            report["usb_image_sha256"] = usb_sha
            report["usb_installer_booted"] = True
        report["passed"] = True
    finally:
        (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report), flush=True)


if __name__ == "__main__":
    main()
