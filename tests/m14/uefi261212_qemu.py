"""Exercise the actual media EFI image above 4 GiB under QEMU OVMF."""
import argparse
import hashlib
import json

from recovery261212_qemu import ROOT, handoff, ui


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--medium", choices=("iso", "usb"), default="usb")
    parser.add_argument("--expect-old-rejection", action="store_true")
    args = parser.parse_args()
    manifest = json.loads(ui.manifest_path12().read_text())
    image = ROOT / "dist" / (ui.IMAGE12 + (".iso" if args.medium == "iso" else "-usb.img"))
    media_sha = hashlib.sha256(image.read_bytes()).hexdigest()
    assert manifest["artifacts"][image.name]["sha256"] == media_sha
    work = ui.q.new_work("m2612-12-large-ram")
    disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    ready = "LOADER_REJECT: loader image size" if args.expect_old_rejection else "M6_WIZARD_READY"
    guest = ui.guest(work / "boot", disk, media=args.medium, ready=ready, ram=5120)
    guest.args[guest.args.index("-machine") + 1] += ",max-ram-below-4g=512M"
    if args.expect_old_rejection:
        # Keep the rejecting guest alive in its halt loop for serial readback.
        device = guest.args.index("isa-debug-exit,iobase=0xf4,iosize=0x04")
        del guest.args[device - 1:device + 1]
        guest.expected_build_id = None
    out = ROOT / "build/m14-native/2612-12" / ui.IMAGE12
    out.mkdir(parents=True, exist_ok=True)
    try:
        with guest:
            log = guest.log()
            assert "ENGINE_OS_LOADER build=" + manifest["build_id"] in log
            if args.expect_old_rejection:
                assert "ENGINE_OS_KERNEL_ENTRY" not in log and "M6_WIZARD_READY" not in log
                observation = dict(rejected=True, loader_error=ready)
            else:
                observation = handoff(log)
                assert observation["image_above_4g"], observation
        report = dict(passed=True, source_commit=manifest["source_commit"], build_id=manifest["build_id"],
                      media_sha256=media_sha, **observation)
        (out / f"{args.medium}-large-ram.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(report))
    finally:
        (out / f"{args.medium}-large-ram.log").write_text(guest.log(), encoding="utf-8")


if __name__ == "__main__":
    main()
