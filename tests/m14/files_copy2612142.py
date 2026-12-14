"""Copy 500 MB through the installed Files desktop on the exact ISO."""
import ctypes as c
import hashlib
import json
import os
import random
import secrets
import struct
import time

os.environ.setdefault("ENGACER12_IMAGE", "EngacerOS-M14R2612142")

from dll261205_qemu import ROOT, StoppedDisk, desktop, files, install_system, library, ui
from fixture1 import types

SIZE = 500_000_000
BLOCK = 4096
LEAF = "native-copy-500mb.bin"
SOURCE = "/Users/Owner/Documents/" + LEAF
DESTINATION = "/Users/Owner/Downloads/" + LEAF


def desk_job(guest):
    raw = ui.memory(guest, ui.symbol("file_job_state11", installed=True)[0], 88)
    active, waiting = struct.unpack_from("<2I", raw)
    total, done = struct.unpack_from("<2Q", raw, 72)
    return dict(active=active, waiting=waiting, bytes_done=done, bytes_total=total)


def wait_job(guest, predicate, timeout):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        status = desk_job(guest)
        if predicate(status):
            return status
        time.sleep(.2)
    raise TimeoutError((desk_job(guest), files.app(guest)))


def sha_volume_file(volume, path):
    entry = next(e for e in volume.volume.entries if e.kind == 1 and e.path == path.encode())
    assert entry.size == SIZE
    digest = hashlib.sha256()
    volume.file.seek(volume.offset + entry.first * BLOCK)
    for offset in range(0, SIZE, 1024**2):
        n = min(1024**2, SIZE - offset)
        body = volume.file.read(n)
        assert len(body) == n
        digest.update(body)
    return digest.hexdigest()


def main():
    out = ROOT / "build/m14-native/2612-14-2"
    out.mkdir(parents=True, exist_ok=True)
    manifest = json.loads(ui.manifest_path12().read_text())
    iso_path = ui.iso_path12()
    iso_sha = files.sha_file(iso_path)
    assert manifest["artifacts"][iso_path.name]["sha256"] == iso_sha
    work = ui.q.new_work("m2612-14-2-files-copy")
    disk = ui.q.sparse_disk(work / "owned.img", 3 * 1024**3)
    lib = library()
    seed = secrets.randbits(64)
    rng = random.Random(seed)
    expected = hashlib.sha256()
    report = dict(passed=False, source_commit=manifest["source_commit"], build_id=manifest["build_id"],
                  iso_sha256=iso_sha, seed=seed, bytes=SIZE, work=work.name)

    @types.SOURCE
    def seed_source(context, offset, output, size):
        body = rng.randbytes(size)
        expected.update(body)
        c.memmove(output, body, size)
        return 0

    try:
        install_system(work, disk, out)
        assert "M7_DESKTOP_READY build=" + manifest["build_id"] in (out / "install.log").read_text()
        volume = StoppedDisk(disk, lib)
        try:
            assert lib.v6_put(c.byref(volume.volume), SOURCE.encode(), SIZE, seed_source, None) == 0
            assert sha_volume_file(volume, SOURCE) == expected.hexdigest()
        finally:
            volume.close()

        guest = ui.guest(work / "copy", disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(guest)
        try:
            with guest:
                assert "M7_DESKTOP_READY build=" + manifest["build_id"] in guest.log()
                pointer = ui.Pointer(guest)
                pointer.drain()
                desktop.c.key(guest, "esc")
                desktop.close_all(guest, pointer)
                desktop.launch(guest, pointer, "files", 1)
                files.visit(guest, pointer, "/Users/Owner/Documents")
                pointer.desktop(files.item(guest, pointer, LEAF), True)
                assert files.selected(guest) == [SOURCE]
                desktop.c.key(guest, "ctrl", "c")
                files.visit(guest, pointer, "/Users/Owner/Downloads")
                assert files.app(guest)["path"] == "/Users/Owner/Downloads"
                assert DESTINATION not in files.entries(guest)

                desktop.c.key(guest, "ctrl", "v")
                report["cancelled_at"] = wait_job(guest, lambda status: status["active"] and status["bytes_done"] > 0, 20)
                assert DESTINATION not in files.entries(guest)
                desktop.c.key(guest, "esc")
                wait_job(guest, lambda status: not status["active"], 20)
                assert DESTINATION not in files.entries(guest) and SOURCE in files.entries(guest)
                assert "Cancelled" in files.app(guest)["notice"]

                started = time.monotonic()
                desktop.c.key(guest, "ctrl", "v")
                report["started"] = wait_job(guest, lambda status: status["active"], 20)
                report["finished"] = wait_job(guest, lambda status: not status["active"], 1200)
                pointer.drain()
                report["copy_seconds"] = round(time.monotonic() - started, 2)
                assert report["finished"]["bytes_done"] == SIZE * 2
                assert desktop.c.flag(guest, "file_job_error11") == 0
                table = files.entries(guest)
                assert table[SOURCE]["size"] == SIZE == table[DESTINATION]["size"]
                assert table[SOURCE]["crc"] == table[DESTINATION]["crc"]
                ui.raw_shot(guest, out, "files-completed", True)
        finally:
            (out / "copy.log").write_text(guest.log(), encoding="utf-8")
        volume = StoppedDisk(disk, lib)
        try:
            report["source_sha256"] = sha_volume_file(volume, SOURCE)
            report["copy_sha256"] = sha_volume_file(volume, DESTINATION)
            assert report["source_sha256"] == report["copy_sha256"] == expected.hexdigest()
        finally:
            volume.close()
        report["passed"] = True
    finally:
        (out / "release-acceptance.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(report, indent=2), flush=True)


if __name__ == "__main__":
    main()
