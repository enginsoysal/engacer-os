"""Capture native M14.11 cancelling an active HTTPS installer download tasks."""
import hashlib
import json
import os
import re
import struct
import time
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-download-cancel-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-download-cancel")
    captures = {}
    report = dict(build_id=baseline["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=proof["source_sha256"], captures=captures)
    mapping = ui.MAPS74[True].split("kernel_network_download-kernel.o:(.bss)", 1)[1]
    match = re.search(r"^\s*([0-9a-f]+)\s+[0-9a-f]+\s+[0-9a-f]+\s+\d+\s+info$", mapping, re.M)
    assert match
    address = int(match[1], 16)
    extra = ["-cpu", "max,x2apic=off", "-rtc", "base=utc,clock=host",
             "-netdev", "user,id=handbook", "-device", "e1000,netdev=handbook"]
    with ui.guest(work / "desktop", disk, media="installed", ready="M7_DESKTOP_READY",
                  resolution=(1920, 1080), ram=512, extra=extra) as guest:
        ui.s.normal_boot(guest)
        assert "M7_DESKTOP_READY build=" + baseline["build_id"] in guest.log()
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)

        def capture(name, action=None):
            if action is not None:
                pointer.desktop(action, True)
            pointer.drain()
            guest.qmp("stop")
            try:
                ui.raw_shot(guest, target, name, True)
            finally:
                guest.qmp("cont")
            path = target / (name + ".png")
            captures[name] = dict(screenshot=path.name, sha256=hashlib.sha256(path.read_bytes()).hexdigest())
            (target / "results.json").write_bytes((json.dumps(report, indent=2) + "\n").encode())
            print(f"Captured {name}", flush=True)


        guest.wait("M7_DHCP_CONFIGURED", timeout=40)
        t.launch(guest, pointer, "browser", 17)
        pointer.desktop(15009, True)
        pointer.desktop(15010, True, settle=False)
        deadline = time.monotonic() + 90
        while True:
            status = ui.memory(guest, address, 288)
            state = struct.unpack_from("<I", status)[0]
            received = struct.unpack_from("<Q", status, 16)[0]
            if state == 3 and received >= 65536:
                break
            if state >= 4:
                raise RuntimeError(f"Transfer ended in state {state} before cancellation")
            if time.monotonic() > deadline:
                raise TimeoutError("Active download progress did not appear")
            time.sleep(.05)
        partial_path = status[32:288].split(b"\0", 1)[0].decode()
        capture("downloads-active")
        pointer.desktop(69, True, settle=False)
        pointer.drain()
        assert struct.unpack_from("<I", ui.memory(guest, address, 4))[0] == 6
        assert partial_path not in t.f.entries(guest)
        report["bytes_before_cancel"] = received
        report["partial_path_not_published"] = True
        capture("downloads-cancelled")
        capture("downloads-folder-after-cancel", 70)


if __name__ == "__main__":
    main()
