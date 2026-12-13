"""Exercise the shipped Firefox download and review on a disposable installed QEMU disk."""
import hashlib
import json
import re
import struct
import sys
import time
from pathlib import Path

from dll261205_qemu import desktop, files, task, ui
from helper261204_baseline_qemu import worker_output

MOZILLA_SHA256 = "6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681"


def main(disk, out):
    manifest = json.loads(ui.manifest_path12().read_text())
    sha = hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
    assert manifest["artifacts"][ui.IMAGE12 + ".iso"]["sha256"] == sha
    work = ui.q.new_work("m2612-11-firefox")
    extra = ["-cpu", "max,x2apic=off", "-rtc", "base=utc,clock=host",
             "-netdev", "user,id=browsernet", "-device", "e1000,netdev=browsernet,mac=52:54:00:14:11:01"]
    boot = ui.guest(work / "browser", disk, media="installed", ready="M7_DESKTOP_READY",
                    resolution=(1920, 1080), ram=512, extra=extra)
    report = dict(iso_sha256=sha, build_id=manifest["build_id"], download_verified=False,
                  install_verified=False, browser_engine_verified=False)
    mapping = ui.MAPS74[True].split("kernel_network_download-kernel.o:(.bss)", 1)[1]
    address = int(re.search(r"^\s*([0-9a-f]+)\s+[0-9a-f]+\s+[0-9a-f]+\s+\d+\s+info$", mapping, re.M)[1], 16)
    path = None
    try:
        ui.s.normal_boot(boot)
        with boot as guest:
            assert "M7_DESKTOP_READY build=" + manifest["build_id"] in guest.log()
            pointer = ui.Pointer(guest)
            pointer.drain()
            desktop.c.key(guest, "esc")
            guest.wait("M7_DHCP_CONFIGURED", timeout=90)
            desktop.close_all(guest, pointer)
            desktop.launch(guest, pointer, "browser", 17)
            pointer.desktop(15009, True)
            pointer.desktop(15010, True, settle=False)
            deadline = time.monotonic() + 300
            while time.monotonic() < deadline:
                raw = ui.memory(guest, address, 288)
                state, _, error = struct.unpack_from("<III", raw)
                received = struct.unpack_from("<Q", raw, 16)[0]
                if state >= 4:
                    break
                time.sleep(.25)
            message = struct.unpack_from("<Q", raw, 24)[0]
            text = ui.memory(guest, message, 180).split(b"\0", 1)[0].decode(errors="replace") if message else ""
            report["download"] = dict(state=state, error=error, bytes=received, message=text)
            if state == 4:
                path = raw[32:288].split(b"\0", 1)[0].decode()
                assert path.startswith("/Users/Owner/Downloads/Firefox-") and path.endswith(".msi")
                report["download_path"] = path
                desktop.close_all(guest, pointer)
                desktop.launch(guest, pointer, "files", 1)
                files.visit(guest, pointer, "/Users/Owner/Downloads")
                files.double(guest, pointer, files.item(guest, pointer, path.rsplit("/", 1)[-1]))
                try:
                    output = task(guest, pointer, 12000)
                except AssertionError as error:
                    report["review_error"] = str(error)
                    report["review_worker_output"] = worker_output(guest)
                else:
                    report["review_worker_output"] = output
                    if files.has(guest, 12001):
                        pointer.desktop(12001, True)
                        try:
                            report["install_worker_output"] = task(guest, pointer, 12003, timeout=600)
                        except AssertionError as error:
                            report["install_error"] = str(error)
                        else:
                            firefox = [name for name in files.entries(guest)
                                       if name.startswith("/Applications/Windows/")
                                       and name.lower().endswith("/firefox.exe")]
                            report["installed_firefox_paths"] = firefox
                            report["install_verified"] = bool(firefox)
                report["notice"] = files.app(guest)["notice"]
        if path:
            downloaded = ui.s.s.document(disk, path, 128 * 1024**2)
            report["download_sha256"] = hashlib.sha256(downloaded).hexdigest()
            report["download_verified"] = report["download_sha256"] == MOZILLA_SHA256
    finally:
        out.mkdir(parents=True, exist_ok=True)
        (out / "firefox.log").write_text(boot.log(), encoding="utf-8")
        (out / "firefox.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(report, indent=2), flush=True)


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]))
