"""Capture native M14.11 Browser DNS and TLS failure messages tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-network-errors-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-network-errors")
    captures = {}
    report = dict(build_id=baseline["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=proof["source_sha256"], captures=captures)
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
        for host, label in (("engacer-handbook.invalid", "dns"),
                            ("expired.badssl.com", "tls")):
            pointer.desktop(15002, True)
            c.type_text(guest, host)
            marker = len(guest.log())
            pointer.desktop(15003, True)
            guest.wait("M7_DOWNLOAD_FAILED", marker, timeout=100)
            capture(f"browser-{label}-failure")
            report[label] = next(line for line in guest.log()[marker:].splitlines()
                                 if line.startswith("M7_DOWNLOAD_FAILED"))
        (target / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
