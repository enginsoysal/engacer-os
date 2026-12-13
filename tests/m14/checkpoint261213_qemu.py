"""Prove the exact USB image leaves the real failing checkpoint visible."""
import json

from ownership261213_qemu import ROOT, sha, ui


def main():
    work = ui.q.new_work("m2612-13-no-nx")
    disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    guest = ui.guest(work / "boot", disk, media="usb", ram=128, ready="NX_REQUIRED",
                     extra=["-cpu", "max,nx=off"])
    index = guest.args.index("isa-debug-exit,iobase=0xf4,iosize=0x04")
    del guest.args[index - 1:index + 1]
    out = ROOT / "build/m14-native/2612-13" / ui.IMAGE12
    out.mkdir(parents=True, exist_ok=True)
    try:
        with guest:
            log = guest.log()
            assert "UEFI_BOOT_STEP 02 - Build kernel page tables" in log
            assert "UEFI_BOOT_STEP 03" not in log and "M6_WIZARD_READY" not in log
            ui.raw_shot(guest, out, "nx-negative", False)
        usb = ROOT / "dist" / (ui.IMAGE12 + "-usb.img")
        report = dict(passed=True, usb_sha256=sha(usb.read_bytes()), last_marker=2, error="NX_REQUIRED")
        (out / "nx-negative.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    finally:
        (out / "nx-negative.log").write_text(guest.log(), encoding="utf-8")


if __name__ == "__main__":
    main()
