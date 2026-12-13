"""Verify the exact UEFI media, durable MSI interruption and neighbor isolation."""
import argparse
import hashlib
import json
import re
import secrets
from pathlib import Path
from contextlib import contextmanager

from dll261205_qemu import A, B, ROOT, StoppedDisk, build, files, front, install_pair, library, task, ui
from m1 import command, pinned_tools
from repair261209_qemu import PEER_DLL, PEER_MARKER, WINDOWS_EXPORTS, run, select

JOURNAL = A + "/.EngacerMSI/transaction.bin"
PRODUCT = A + "/product.bin"
DOCUMENT = "/Users/Owner/Documents/Welcome.txt"


def sha(data):
    return hashlib.sha256(data).hexdigest()


def handoff(log):
    image = re.search(r"UEFI_LOADED_IMAGE base=(0x[0-9a-f]+) size=(0x[0-9a-f]+)", log)
    low = re.search(r"UEFI_LOW_HANDOFF base=(0x[0-9a-f]+) size=(0x[0-9a-f]+)", log)
    assert image and low and "ENGINE_OS_KERNEL_ENTRY" in log
    image_base, image_size = (int(value, 16) for value in image.groups())
    base, size = (int(value, 16) for value in low.groups())
    assert image_base and image_size and 0 < size <= 4096 and 0 < base < 2**32
    assert base % 4096 == 0 and base + size <= 2**32
    assert base >= image_base + image_size or image_base >= base + size
    return dict(image_base=image_base, image_size=image_size, handoff_base=base, handoff_size=size,
                image_above_4g=image_base >= 2**32)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--resume-before-baseline", type=Path)
    args = parser.parse_args()
    manifest = json.loads(ui.manifest_path12().read_text())
    iso_sha = sha(ui.iso_path12().read_bytes())
    usb = ROOT / "dist" / (ui.IMAGE12 + "-usb.img")
    usb_sha = sha(usb.read_bytes())
    assert manifest["artifacts"][ui.IMAGE12 + ".iso"]["sha256"] == iso_sha
    assert manifest["artifacts"][usb.name]["sha256"] == usb_sha
    work = ui.q.new_work("m2612-12-recovery")
    out = ROOT / "build/m14-native/2612-12" / ui.IMAGE12
    out.mkdir(parents=True, exist_ok=True)
    disk = args.resume_before_baseline or ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    peer_value, registry_value = secrets.randbits(32), secrets.randbits(32)
    result = dict(passed=False, source_commit=manifest["source_commit"], build_id=manifest["build_id"],
                  iso_sha256=iso_sha, usb_sha256=usb_sha, boot={}, observations=[], snapshots={})
    if args.resume_before_baseline:
        previous = json.loads((out / "results.json").read_text())
        assert not previous["passed"] and previous["iso_sha256"] == iso_sha
        assert not previous["observations"] and not previous["snapshots"]
        (out / "before-baseline-retry.json").write_text(json.dumps(previous, indent=2) + "\n", encoding="utf-8")
        (out / "before-baseline-retry.log").write_bytes((out / "baseline.log").read_bytes())
        result["boot"] = previous["boot"]
        result["resumed_before_baseline"] = True
    document = ui.s.s.document

    @contextmanager
    def boot(phase):
        guest = ui.guest(work / phase, disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(guest)
        try:
            with guest:
                assert "M7_DESKTOP_READY build=" + manifest["build_id"] in guest.log()
                result["boot"][phase] = handoff(guest.log())
                yield guest, ui.Pointer(guest)
        finally:
            (out / (phase + ".log")).write_text(guest.log(), encoding="utf-8")

    def snapshot(phase):
        volume = StoppedDisk(disk, library())
        try:
            paths = [entry.path.decode() for entry in volume.volume.entries if entry.kind == 1
                     and entry.path.decode().startswith(B + "/")]
        finally:
            volume.close()
        assert B + "/product.bin" in paths and PEER_DLL in paths
        # The independent extent reader validates GPT, metadata CRC and file CRC.
        record = {path: sha(document(disk, path, 32 * 1024 * 1024)) for path in sorted([DOCUMENT, *paths])}
        result["snapshots"][phase] = record
        return record

    def verify(expected, actual):
        if expected != actual:
            raise ValueError("Preserved app or user bytes differ")

    def peer(phase, guest, pointer, mode):
        output = run(guest, pointer, B, f"recovery-peer-{mode}.exe", 70 if mode == "wrong" else PEER_MARKER)
        result["observations"].append(dict(phase=phase, mode=mode, output=output))

    try:
        if not args.resume_before_baseline:
            # USB is a separately hashed asset. Keep the ISO install target untouched.
            usb_target = ui.q.sparse_disk(work / "usb-target.img", 2 * 1024**3)
            usb_guest = ui.guest(work / "usb", usb_target, media="usb", ready="M6_WIZARD_READY", ram=128)
            with usb_guest:
                result["boot"]["usb"] = handoff(usb_guest.log())
            (out / "usb.log").write_text(usb_guest.log(), encoding="utf-8")

            install_pair(work, disk, out, manifest["build_id"], include_a=False)
            result["boot"]["iso"] = handoff((out / "install.log").read_text())
            obj, dll = work / "peer.obj", work / "peer.dll"
            tools = pinned_tools()
            command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2",
                     f"-DBUNDLE_IDENTITY={peer_value}u", "-c", ROOT / "tests/m14/private1410_dll.c", "-o", obj])
            command([tools["lld-link"], "/dll", "/noentry", "/nodefaultlib", "/timestamp:0",
                     "/out:" + str(dll), obj])
            volume = StoppedDisk(disk, library())
            try:
                volume.mkdir(B + "/System")
                volume.mkdir(B + "/System/System32")
                volume.put(PEER_DLL, dll.read_bytes())
                for mode in ("write", "read", "wrong"):
                    expected = registry_value ^ 1 if mode == "wrong" else registry_value
                    flags = [f"-DEXPECT_DLL={peer_value}u", f"-DEXPECT_REGISTRY={expected}u"]
                    if mode == "write":
                        flags.append("-DWRITE_VALUE")
                    probe = build(work / mode, source=ROOT / "tests/m14/remove261208_probe.c", extra_flags=flags,
                                  kernel_exports=WINDOWS_EXPORTS,
                                  registry_exports=("RegOpenKeyExW", "RegCloseKey"))
                    volume.put(B + f"/recovery-peer-{mode}.exe", probe.read_bytes())
            finally:
                volume.close()

        with boot("baseline") as (guest, pointer):
            assert not any(path == A or path.startswith(A + "/") for path in files.entries(guest))
            peer("baseline", guest, pointer, "write")
            peer("baseline", guest, pointer, "read")
        before = snapshot("baseline")

        with boot("interrupted") as (guest, pointer):
            front(guest, pointer)
            pointer.desktop(12001, True)
            marker = len(guest.log())
            pointer.desktop(12003, True, settle=False)
            guest.wait("Verifying installed application ownership.", marker, timeout=600)
            guest.qmp("stop")
            entries = files.entries(guest)
            assert JOURNAL in entries and PRODUCT not in entries
            assert "M8_JOB_DONE" not in guest.log()[marker:]
            try:
                guest.qmp("quit")
            except (EOFError, OSError):
                pass
        journal = document(disk, JOURNAL, 512 * 1024)
        assert journal
        result["interrupted_journal_sha256"] = sha(journal)
        verify(before, snapshot("interrupted"))

        with boot("recover") as (guest, pointer):
            assert JOURNAL in files.entries(guest) and PRODUCT not in files.entries(guest)
            select(guest, pointer, A)
            pointer.desktop(12002, True)
            result["recovery_output"] = task(guest, pointer, 12003, timeout=600)
            assert not any(path == A or path.startswith(A + "/") for path in files.entries(guest))
            peer("recovered", guest, pointer, "read")
        verify(before, snapshot("recovered"))

        with boot("cold-readback") as (guest, pointer):
            assert not any(path == A or path.startswith(A + "/") for path in files.entries(guest))
            peer("cold-readback", guest, pointer, "read")
            peer("wrong-registry", guest, pointer, "wrong")
        after = snapshot("cold-readback")
        verify(before, after)
        try:
            verify({**before, DOCUMENT: sha(b"deliberately wrong user document")}, after)
        except ValueError as error:
            result["negative_document_control"] = str(error)
        else:
            raise AssertionError("Wrong document expectation passed")
        result["passed"] = True
    finally:
        (out / "results.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
