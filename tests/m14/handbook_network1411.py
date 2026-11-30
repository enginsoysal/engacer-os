"""Capture native M14.11 Browser and Downloads tasks."""
import hashlib
import json
import os
import sys
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    online = "--online" in sys.argv
    target = stage / ("handbook-network-online" if online else "handbook-network-captures")
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-network")
    captures = {}
    report = dict(build_id=baseline["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=proof["source_sha256"], captures=captures)
    extra = []
    if online:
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


        t.launch(guest, pointer, "browser", 17)
        if online:
            guest.wait("M7_DHCP_CONFIGURED", timeout=40)
            pointer.desktop(15002, True)
            c.type_text(guest, "example.com")
            pointer.desktop(15003, True)
            guest.wait("M74_BROWSER_PAGE_LOADED", timeout=40)
            capture("browser-remote-page")
            capture("browser-back-home", 15000)

            t.launch(guest, pointer, "downloads", 5)
            capture("downloads-connected")
            pointer.desktop(67, True)
            pointer.desktop(71, True)
            c.key(guest, "ctrl", "l")
            c.type_text(guest, "https")
            c.key(guest, "shift", "semicolon")
            c.type_text(guest, "//example.com/")
            before = len(guest.log())
            pointer.desktop(68, True)
            guest.wait("M7_HTTPS_DOWNLOAD_SAVED", after=before, timeout=40)
            capture("downloads-saved")
            assert any(path.startswith("/Users/Owner/Downloads/Download") and path.endswith(".bin")
                       for path in t.f.entries(guest))
            capture("downloads-saved-file", 70)
            return
        capture("browser-home")
        capture("browser-links", 15005)
        capture("browser-read-page", 15005)
        pointer.desktop(15002, True)
        c.type_text(guest, 'http')
        c.key(guest, 'shift', 'semicolon')
        c.type_text(guest, '//example.com/')
        capture("browser-https-required", 15003)
        capture("browser-stopped", 15004)
        capture("browser-choices", 15009)
        pointer.desktop(15009, True)

        t.launch(guest, pointer, "downloads", 5)
        capture("downloads-controls")
        pointer.desktop(71, True)
        c.key(guest, "ctrl", "l")
        c.type_text(guest, 'http')
        c.key(guest, 'shift', 'semicolon')
        c.type_text(guest, '//example.com/')
        capture("downloads-https-required", 68)
        capture("downloads-folder", 70)


if __name__ == "__main__":
    main()
