"""Capture offline Disk tools native format and GPT repair on a new disposable QEMU disk."""
import hashlib
import json
import struct
import zlib

from handbook_apps1411 import ROOT, c, ui


def main():
    target = ROOT / "build/m14-native/stage11/handbook-offline-disks-captures"
    target.mkdir(exist_ok=True)
    release = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    build_id = release["build_id"]
    iso_sha256 = hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
    assert iso_sha256 == release["iso_sha256"]
    work = ui.q.new_work("m1411-handbook-offline-disks")
    disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    captures = {}

    def capture(guest, name, installed=False):
        guest.qmp("stop")
        try:
            ui.raw_shot(guest, target, name, installed)
        finally:
            guest.qmp("cont")
        path = target / (name + ".png")
        captures[name] = dict(screenshot=path.name, sha256=hashlib.sha256(path.read_bytes()).hexdigest())
        print(f"Captured {name}", flush=True)


    def open_tools(guest):
        pointer = ui.Pointer(guest)
        pointer.drain()
        for action in (2, 50011, 2, 100, 90):
            c.wizard(guest, pointer, action)
        return pointer

    def apply(guest, pointer, operation):
        c.wizard(guest, pointer, 226)
        marker = c.wizard(guest, pointer, 228)
        guest.wait(f"M71_DISK_APPLIED op=0x{operation:016x}", marker, timeout=120)

    with ui.guest(work / "format", disk, resolution=(1280, 800), ram=128) as guest:
        pointer = open_tools(guest)
        capture(guest, "offline-disk-tools")
        c.wizard(guest, pointer, 213)
        apply(guest, pointer, 2)
        for action in (300, 210, 223):
            c.wizard(guest, pointer, action)
        apply(guest, pointer, 3)
        for action in (300, 212, 225):
            c.wizard(guest, pointer, action)
        capture(guest, "offline-native-format-review")
        apply(guest, pointer, 6)
        capture(guest, "offline-native-format-completed")

    with disk.open("r+b") as stream:
        stream.seek(512 + 16)
        checksum = stream.read(4)
        stream.seek(512 + 16)
        stream.write(bytes([checksum[0] ^ 1]) + checksum[1:])

    with ui.guest(work / "repair", disk, firmware="bios", resolution=(1280, 800), ram=128) as guest:
        pointer = open_tools(guest)
        capture(guest, "offline-gpt-damaged")
        c.wizard(guest, pointer, 215)
        capture(guest, "offline-gpt-choose-copy")
        c.wizard(guest, pointer, 230)
        capture(guest, "offline-gpt-repair-review")
        apply(guest, pointer, 8)
        capture(guest, "offline-gpt-repaired")

    with disk.open("rb") as stream:
        stream.seek(512)
        header = bytearray(stream.read(512))
    assert header[:8] == b"EFI PART"
    size, stored_crc = struct.unpack_from("<II", header, 12)
    header[16:20] = bytes(4)
    assert zlib.crc32(header[:size]) == stored_crc

    report = dict(passed=True, build_id=build_id, iso_sha256=iso_sha256, captures=captures)
    (target / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
