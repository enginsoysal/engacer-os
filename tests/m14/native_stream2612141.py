"""Install the exact ISO, then run the production V6 stream on its stopped disk."""
import ctypes as c
import hashlib
import json
import os
import random
import secrets

os.environ.setdefault("ENGACER12_IMAGE", "EngacerOS-M14R2612141")

from dll261205_qemu import ROOT, StoppedDisk, install_system, library, ui


SIZE = 500_000_000
BLOCK = 4096
TARGET = b"/Users/Owner/Documents/native-stream-500mb.bin"
CANCELLED = b"/Users/Owner/Documents/native-stream-cancelled.bin"


def peak_working_set():
    class MemoryCounters(c.Structure):
        _fields_ = [("size", c.c_ulong), ("faults", c.c_ulong)] + [
            (name, c.c_size_t) for name in (
                "peak", "current", "peak_paged", "paged",
                "peak_nonpaged", "nonpaged", "pagefile", "peak_pagefile"
            )
        ]
    kernel = c.windll.kernel32
    kernel.GetCurrentProcess.restype = c.c_void_p
    counters = MemoryCounters()
    counters.size = c.sizeof(counters)
    assert c.windll.psapi.GetProcessMemoryInfo(c.c_void_p(kernel.GetCurrentProcess()),
                                              c.byref(counters), counters.size)
    return counters.peak


def main():
    out = ROOT / "build/m14-native/2612-14-1"
    out.mkdir(parents=True, exist_ok=True)
    manifest = json.loads(ui.manifest_path12().read_text())
    iso_path = ui.iso_path12()
    iso_hash = hashlib.sha256()
    with iso_path.open("rb") as media:
        for chunk in iter(lambda: media.read(1024 * 1024), b""):
            iso_hash.update(chunk)
    iso_sha = iso_hash.hexdigest()
    assert manifest["artifacts"][iso_path.name]["sha256"] == iso_sha
    work = ui.q.new_work("m2612-14-1-native-stream")
    disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    install_system(work, disk, out)
    assert "M7_DESKTOP_READY build=" + manifest["build_id"] in (out / "install.log").read_text()
    lib = library()
    seed = secrets.randbits(64)
    rng = random.Random(seed)
    expected = hashlib.sha256()
    peak_before = peak_working_set()
    volume = StoppedDisk(disk, lib)
    try:
        vp = c.byref(volume.volume)
        assert lib.v6_stream_begin(vp, CANCELLED, (1 << 64) - 1) == 5
        assert lib.v6_stream_begin(vp, CANCELLED, SIZE) == 0
        assert lib.v6_stream_begin(vp, TARGET, SIZE) == 8
        data = rng.randbytes(BLOCK)
        assert lib.v6_stream_append(vp, data, len(data)) == 0
        lib.v6_stream_abort(vp)
        assert not any(e.kind and e.path == CANCELLED for e in volume.volume.entries)
        assert lib.v6_stream_begin(vp, TARGET, SIZE) == 0
        for offset in range(0, SIZE, BLOCK):
            data = rng.randbytes(min(BLOCK, SIZE - offset))
            expected.update(data)
            assert lib.v6_stream_append(vp, data, len(data)) == 0
        assert not any(e.kind and e.path == TARGET for e in volume.volume.entries)
        assert lib.v6_stream_finish(vp) == 0
    finally:
        volume.close()
    volume = StoppedDisk(disk, lib)
    try:
        assert lib.v6_verify(c.byref(volume.volume), TARGET) == 0
        entry = next(e for e in volume.volume.entries if e.kind and e.path == TARGET)
        assert entry.size == SIZE
        assert not any(e.kind and e.path == CANCELLED for e in volume.volume.entries)
        volume.file.seek(volume.offset + entry.first * BLOCK)
        actual = hashlib.sha256()
        for offset in range(0, SIZE, BLOCK):
            n = min(BLOCK, SIZE - offset)
            data = volume.file.read(n)
            assert len(data) == n
            actual.update(data)
        assert actual.digest() == expected.digest()
    finally:
        volume.close()
    peak_after = peak_working_set()
    assert peak_after - peak_before < 16 * 1024**2
    report = dict(passed=True, source_commit=manifest["source_commit"], build_id=manifest["build_id"],
                  iso_sha256=iso_sha, seed=seed, bytes=SIZE, sha256=actual.hexdigest(),
                  input_buffer_bytes=BLOCK, readback_buffer_bytes=BLOCK,
                  host_peak_working_set_before=peak_before, host_peak_working_set_after=peak_after,
                  negative_controls=["capacity refused", "second stream refused", "aborted file absent"],
                  scope="QEMU ISO install and desktop boot. Production V6 C stream compiled and exercised on the stopped guest disk from the host.")
    (out / "release-acceptance.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2), flush=True)


if __name__ == "__main__":
    main()
