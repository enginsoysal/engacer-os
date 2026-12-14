"""Import a 500 MB FAT32 file through Files on the exact released ISO."""
from array import array
import json
import os
import random
import secrets
import struct
import time

os.environ.setdefault("ENGACER12_IMAGE", "EngacerOS-M14R2612143")

from dll261205_qemu import ROOT, StoppedDisk, desktop, files, install_system, library, ui
from files_copy2612142 import SIZE, sha_volume_file, wait_job
from media import fat32

NAME = "LARGE.BIN"
TARGET = "/Users/Owner/Downloads/" + NAME
DISK_BYTES = 1024**3
SECTOR = 512
CLUSTER = 4096


def make_fat32_usb(work, seed):
    disk = ui.q.sparse_disk(work / "owned-usb.img", DISK_BYTES)
    # Reuse the repository BPB and FSInfo template, adapting its geometry.
    template = fat32([])
    header = template[:32 * SECTOR]
    del template
    reserved, fat_sectors, fats = 32, 2048, 2
    data_sector = reserved + fat_sectors * fats
    total_sectors = DISK_BYTES // SECTOR
    header[13] = CLUSTER // SECTOR
    struct.pack_into("<I", header, 32, total_sectors)
    struct.pack_into("<I", header, 36, fat_sectors)
    header[6 * SECTOR:7 * SECTOR] = header[:SECTOR]
    file_clusters = (SIZE + CLUSTER - 1) // CLUSTER
    cluster_count = (total_sectors - data_sector) // (CLUSTER // SECTOR)
    assert 65525 <= cluster_count and file_clusters + 1 <= cluster_count
    fat = array("I", [0]) * (fat_sectors * SECTOR // 4)
    assert fat.itemsize == 4 and len(fat) >= cluster_count + 2
    fat[:3] = array("I", [0x0FFFFFF8, 0xFFFFFFFF, 0x0FFFFFFF])
    last = 3 + file_clusters - 1
    fat[3:last] = array("I", range(4, last + 1))
    fat[last] = 0x0FFFFFFF
    root = bytearray(CLUSTER)
    root[:11] = b"LARGE   BIN"
    root[11] = 0x20
    struct.pack_into("<HI", root, 26, 3, SIZE)
    rng = random.Random(seed)
    from hashlib import sha256
    expected = sha256()
    with disk.open("r+b") as output:
        output.write(header)
        output.write(fat.tobytes())
        output.write(fat.tobytes())
        assert output.tell() == data_sector * SECTOR
        output.write(root)
        for offset in range(0, SIZE, 1024**2):
            data = rng.randbytes(min(SIZE - offset, 1024**2))
            expected.update(data)
            output.write(data)
    return disk, expected.hexdigest()


def main():
    out = ROOT / "build/m14-native/2612-14-3"
    out.mkdir(parents=True, exist_ok=True)
    manifest = json.loads(ui.manifest_path12().read_text())
    iso_path = ui.iso_path12()
    iso_sha = files.sha_file(iso_path)
    assert manifest["artifacts"][iso_path.name]["sha256"] == iso_sha
    work = ui.q.new_work("m2612-14-3-usb-import")
    disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    seed = secrets.randbits(64)
    usb, expected = make_fat32_usb(work, seed)
    usb_before = files.sha_file(usb)
    report = dict(passed=False, source_commit=manifest["source_commit"], build_id=manifest["build_id"],
                  iso_sha256=iso_sha, seed=seed, bytes=SIZE, usb_fixture_sha256=usb_before,
                  input_sha256=expected, work=work.name)
    try:
        install_system(work, disk, out)
        assert "M7_DESKTOP_READY build=" + manifest["build_id"] in (out / "install.log").read_text()
        guest = ui.guest(work / "import", disk, media="installed", ready="M7_DESKTOP_READY", ram=128,
                         extra=["-drive", f"if=none,id=files-source,format=raw,file={usb}"])
        ui.s.normal_boot(guest)
        try:
            with guest:
                assert "M7_DESKTOP_READY build=" + manifest["build_id"] in guest.log()
                pointer = ui.Pointer(guest)
                pointer.drain()
                desktop.c.key(guest, "esc")
                desktop.close_all(guest, pointer)
                desktop.launch(guest, pointer, "files", 1)
                files.attach(guest, pointer, "files-source", "files-usb")
                pointer.desktop(21000, True)
                pointer.desktop(files.drive(guest), True)
                desktop.c.key(guest, "ret")
                assert files.app(guest)["mode"] == 2 and files.app(guest)["usb_path"] == "/"
                pointer.desktop(files.row(guest, NAME), True)
                assert TARGET not in files.entries(guest)

                pointer.desktop(21004, True, settle=False)
                report["cancelled_at"] = wait_job(guest, lambda status: status["active"] and status["bytes_done"] > 0, 30)
                assert TARGET not in files.entries(guest)
                desktop.c.key(guest, "esc")
                wait_job(guest, lambda status: not status["active"], 30)
                assert TARGET not in files.entries(guest)
                assert "Cancelled" in files.app(guest)["notice"]
                pointer.desktop(files.row(guest, NAME), True)

                started = time.monotonic()
                offset = len(guest.log())
                pointer.desktop(21004, True, settle=False)
                report["started"] = wait_job(guest, lambda status: status["active"], 30)
                report["finished"] = wait_job(guest, lambda status: not status["active"], 1200)
                assert "M12_USB_COOPERATIVE_IMPORTED" in guest.log()[offset:]
                report["import_seconds"] = round(time.monotonic() - started, 2)
                assert report["finished"]["bytes_done"] == SIZE * 2
                assert desktop.c.flag(guest, "file_job_error11") == 0
                assert files.entries(guest)[TARGET]["size"] == SIZE
                files.visit(guest, pointer, "/Users/Owner/Downloads")
                assert files.app(guest)["path"] == "/Users/Owner/Downloads"
                assert NAME in files.names(guest)
                ui.raw_shot(guest, out, "usb-import-completed", True)
        finally:
            (out / "import.log").write_text(guest.log(), encoding="utf-8")
        volume = StoppedDisk(disk, library())
        try:
            report["import_sha256"] = sha_volume_file(volume, TARGET)
            assert report["import_sha256"] == expected
        finally:
            volume.close()
        assert files.sha_file(usb) == usb_before
        report["usb_fixture_unchanged"] = True
        report["passed"] = True
    finally:
        (out / "release-acceptance.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(report, indent=2), flush=True)


if __name__ == "__main__":
    main()
