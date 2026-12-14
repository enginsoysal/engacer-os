"""Verify the production V6 stream at 15 GB on a stopped QEMU disk."""
import argparse
import ctypes as c
import hashlib
import json
import os
from pathlib import Path
import random
import secrets
import subprocess
import sys

os.environ.setdefault("ENGACER12_IMAGE", "EngacerOS-M14R2612144")

from dll261205_qemu import ROOT, StoppedDisk, files, install_system, library, ui
from native_stream2612141 import peak_working_set

SIZE = 15_000_000_000
BLOCK = 4096
PARTIAL = b"/Users/Owner/Documents/interrupted.bin"
TARGET = b"/Users/Owner/Documents/stream-15gb.bin"
ORIGINAL = "/Users/Owner/Documents/Welcome.txt"


def write_pages(lib, volume, path, seed, length):
    ptr = c.byref(volume.volume)
    assert lib.v6_stream_begin(ptr, path, SIZE) == 0
    rng = random.Random(seed)
    digest = hashlib.sha256()
    for offset in range(0, length, BLOCK):
        data = rng.randbytes(min(BLOCK, length - offset))
        assert lib.v6_stream_append(ptr, data, len(data)) == 0
        digest.update(data)
        if offset and offset % (1024**3) == 0:
            print(f"Wrote {offset // 1024**3} GiB", flush=True)
    return digest.hexdigest()


def paths(volume):
    return {entry.path for entry in volume.volume.entries if entry.kind}


def interrupt_child(disk, seed):
    volume = StoppedDisk(disk, library())
    write_pages(volume.lib, volume, PARTIAL, seed, 64 * 1024**2)
    volume.file.flush()
    os.fsync(volume.file.fileno())
    print("STAGED", flush=True)
    sys.stdin.readline()
    raise AssertionError("Expected the parent to terminate this process")


def verify_interruption(disk, seed, lib):
    child = subprocess.Popen([sys.executable, __file__, "--interrupt", str(disk), str(seed)],
                             stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True,
                             env={**os.environ, "ENGACER12_IMAGE": ui.IMAGE12})
    try:
        assert child.stdout.readline().strip() == "STAGED"
        child.kill()
        assert child.wait(timeout=30) != 0
    finally:
        if child.poll() is None:
            child.kill()
            child.wait(timeout=30)
        child.stdin.close()
        child.stdout.close()
    volume = StoppedDisk(disk, lib)
    try:
        assert PARTIAL not in paths(volume)
        assert lib.v6_verify(c.byref(volume.volume), ORIGINAL.encode()) == 0
    finally:
        volume.close()


def main():
    if len(sys.argv) == 4 and sys.argv[1] == "--interrupt":
        interrupt_child(Path(sys.argv[2]), int(sys.argv[3]))
        return
    parser = argparse.ArgumentParser()
    parser.add_argument("--resume", type=Path, help="Reuse an owned disk after successful ISO installation")
    args = parser.parse_args()
    out = ROOT / "build/m14-native/2612-14-5"
    out.mkdir(parents=True, exist_ok=True)
    manifest = json.loads(ui.manifest_path12().read_text())
    iso_path = ui.iso_path12()
    iso_sha = files.sha_file(iso_path)
    assert manifest["artifacts"][iso_path.name]["sha256"] == iso_sha
    if args.resume:
        disk = args.resume.resolve()
        assert disk.name == "owned.img" and disk.stat().st_size == 20 * 1024**3
        log = (disk.parent / "install" / "serial.log").read_text(encoding="utf-8")
        assert "M6_INSTALL_PASS" in log
        (out / "install.log").write_text(log, encoding="utf-8")
    else:
        work = ui.q.new_work("m2612-14-5-native-stream")
        disk = ui.q.sparse_disk(work / "owned.img", 20 * 1024**3)
        install_system(work, disk, out)
    seed = secrets.randbits(64)
    assert "M7_DESKTOP_READY build=" + manifest["build_id"] in (out / "install.log").read_text()
    original = ui.s.s.document(disk, ORIGINAL)
    lib = library()
    verify_interruption(disk, seed, lib)
    print("Interrupted write stayed unpublished", flush=True)
    peak_before = peak_working_set()
    volume = StoppedDisk(disk, lib)
    try:
        assert lib.v6_stream_begin(c.byref(volume.volume), TARGET, (1 << 64) - 1) == 5
        expected = write_pages(lib, volume, TARGET, seed, SIZE)
        assert TARGET not in paths(volume)
        assert lib.v6_stream_finish(c.byref(volume.volume)) == 0
    finally:
        volume.close()
    volume = StoppedDisk(disk, lib)
    try:
        assert PARTIAL not in paths(volume)
        entry = next(entry for entry in volume.volume.entries if entry.kind == 1 and entry.path == TARGET)
        assert entry.size == SIZE
        digest = hashlib.sha256()
        volume.file.seek(volume.offset + entry.first * BLOCK)
        for offset in range(0, SIZE, 1024**2):
            size = min(1024**2, SIZE - offset)
            data = volume.file.read(size)
            assert len(data) == size
            digest.update(data)
        assert digest.hexdigest() == expected
    finally:
        volume.close()
    assert ui.s.s.document(disk, ORIGINAL) == original
    peak_after = peak_working_set()
    assert peak_after - peak_before < 16 * 1024**2
    report = dict(passed=True, bytes=SIZE, iso_sha256=iso_sha, build_id=manifest["build_id"],
                  source_commit=manifest["source_commit"], seed=seed, sha256=expected,
                  stopped_process_after_bytes=64 * 1024**2, interrupted_destination_absent=True,
                  original_document_unchanged=True, host_peak_before=peak_before, host_peak_after=peak_after,
                  scope="Exact ISO installed in QEMU. Production V6 C exercised on the stopped guest disk from the host.")
    (out / "release-acceptance.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2), flush=True)


if __name__ == "__main__":
    main()
