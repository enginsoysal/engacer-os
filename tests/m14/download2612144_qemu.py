"""Exercise the Downloads UI with an exact 500 MiB HTTPS response in QEMU."""
import argparse
import hashlib
import json
import os
import re
import struct
import time

os.environ.setdefault("ENGACER12_IMAGE", "EngacerOS-M14R2612144")

from dll261205_qemu import ROOT, StoppedDisk, desktop, files, install_system, library, ui
from files_observe import type_text

URL = "https://cdn.truefilesize.com/test/test-500mb.bin"
SIZE = 500 * 1024**2
EXPECTED_SHA256 = "19a1b842611bcc8ccf4dc2ae057dc0119d946684a6b8ce9566f288ff841380c6"


def download_state(guest):
    mapping = ui.MAPS74[True].split("kernel_network_download-kernel.o:(.bss)", 1)[1]
    match = re.search(r"^\s*([0-9a-f]+)\s+[0-9a-f]+\s+[0-9a-f]+\s+\d+\s+info$", mapping, re.M)
    assert match
    address = int(match[1], 16)
    raw = ui.memory(guest, address, 288)
    state, _, error = struct.unpack_from("<3I", raw)
    received, message_address = struct.unpack_from("<2Q", raw, 16)
    message = ui.memory(guest, message_address, 160).split(b"\0")[0].decode(errors="replace") if message_address else ""
    path = raw[32:].split(b"\0")[0].decode()
    return dict(state=state, bytes=received, tls_error=error, message=message, path=path)


def wait_download(guest, predicate, timeout, previous_state=None):
    deadline = time.monotonic() + timeout
    previous_bucket = 0
    while time.monotonic() < deadline:
        status = download_state(guest)
        bucket = status["bytes"] // (64 * 1024**2)
        if bucket > previous_bucket:
            print(f"Downloads received {status['bytes']} bytes", flush=True)
            previous_bucket = bucket
        if status["state"] != previous_state and (predicate(status) or status["state"] >= 4):
            return status
        time.sleep(.25)
    raise TimeoutError(download_state(guest))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--expect-old-limit", action="store_true")
    args = parser.parse_args()
    out = ROOT / "build/m14-native/2612-14-4"
    if args.expect_old_limit:
        out /= "old-limit"
    out.mkdir(parents=True, exist_ok=True)
    manifest = json.loads(ui.manifest_path12().read_text())
    iso_path = ui.iso_path12()
    iso_sha = files.sha_file(iso_path)
    assert manifest["artifacts"][iso_path.name]["sha256"] == iso_sha
    work = ui.q.new_work("m2612-14-4-downloads")
    disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    report = dict(passed=False, source_commit=manifest["source_commit"], build_id=manifest["build_id"],
                  iso_sha256=iso_sha, url=URL, expected_bytes=SIZE, expected_sha256=EXPECTED_SHA256,
                  work=work.name)
    try:
        install_system(work, disk, out)
        assert "M7_DESKTOP_READY build=" + manifest["build_id"] in (out / "install.log").read_text()
        guest = ui.guest(work / "download", disk, media="installed", ready="M7_DESKTOP_READY", ram=128,
                         extra=["-cpu", "max,x2apic=off", "-rtc", "base=utc,clock=host", "-netdev", "user,id=downloads",
                                "-device", "e1000,netdev=downloads,mac=52:54:00:14:04:01"])
        ui.s.normal_boot(guest)
        try:
            with guest:
                assert "M7_DESKTOP_READY build=" + manifest["build_id"] in guest.log()
                guest.wait("M7_DHCP_CONFIGURED", timeout=90)
                pointer = ui.Pointer(guest)
                pointer.drain()
                desktop.c.key(guest, "esc")
                desktop.close_all(guest, pointer)
                desktop.launch(guest, pointer, "downloads", 5)
                pointer.desktop(71, True)
                desktop.c.key(guest, "ctrl", "l")
                type_text(guest, URL)
                pointer.desktop(68, True, settle=False)
                receiving = wait_download(guest, lambda status: status["state"] == 3 and status["bytes"] >= 65536, 90)
                if args.expect_old_limit:
                    assert receiving["state"] == 5 and receiving["bytes"] == 0, receiving
                    assert "M7_HTTP_REFUSED status=0x00000000000000c8" in guest.log(), receiving
                    assert receiving["path"] not in files.entries(guest)
                    report["old_limit_refusal"] = receiving
                    report["passed"] = True
                    return
                report["before_cancel"] = receiving
                assert receiving["state"] == 3 and 65536 <= receiving["bytes"] < SIZE, receiving
                pointer.desktop(69, True)
                cancelled = download_state(guest)
                report["cancelled"] = cancelled
                assert cancelled["state"] == 6 and receiving["path"] not in files.entries(guest)

                started = time.monotonic()
                offset = len(guest.log())
                pointer.desktop(68, True, settle=False)
                saved = wait_download(guest, lambda status: status["state"] == 4, 2400, previous_state=6)
                report["saved"] = saved
                report["download_seconds"] = round(time.monotonic() - started, 2)
                assert saved["state"] == 4 and saved["bytes"] == SIZE, saved
                assert "M7_HTTPS_DOWNLOAD_SAVED" in guest.log()[offset:]
                assert files.entries(guest)[saved["path"]]["size"] == SIZE
                ui.raw_shot(guest, out, "downloads-completed", True)
        finally:
            (out / "download.log").write_text(guest.log(), encoding="utf-8")
        volume = StoppedDisk(disk, library())
        try:
            entry = next(e for e in volume.volume.entries if e.kind == 1 and e.path == saved["path"].encode())
            assert entry.size == SIZE
            volume.file.seek(volume.offset + entry.first * 4096)
            digest = hashlib.sha256()
            for offset in range(0, SIZE, 1024**2):
                size = min(SIZE - offset, 1024**2)
                body = volume.file.read(size)
                assert len(body) == size
                digest.update(body)
            report["actual_sha256"] = digest.hexdigest()
            assert report["actual_sha256"] == EXPECTED_SHA256
        finally:
            volume.close()
        report["passed"] = True
    finally:
        (out / "release-acceptance.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(report, indent=2), flush=True)


if __name__ == "__main__":
    main()
