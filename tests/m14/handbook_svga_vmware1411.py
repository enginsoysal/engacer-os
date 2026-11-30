"""Capture the M14.11 display self-test in an owned VMware starter guest."""
import hashlib
import json
from pathlib import Path
import re
import shutil
import uuid
import zipfile

from vmware4 import ROOT, observer_port8, v


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-svga-vmware-captures"
    target.mkdir(exist_ok=True)
    release = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    passed = json.loads((stage / "vmware-results/results.json").read_bytes())
    assert passed["passed"] and passed["build_id"] == release["build_id"]
    assert passed["iso_sha256"] == release["iso_sha256"]
    archive = ROOT / "dist/EngacerOS-M14STAGE11-VMware.zip"
    assert hashlib.sha256(archive.read_bytes()).hexdigest() == passed["starter_sha256"]

    work = target / uuid.uuid4().hex
    work.mkdir()
    with zipfile.ZipFile(archive) as bundle:
        bundle.extractall(work)
    starter = work / "EngacerOS"
    guest = v.Guest(work / "owned-vm", starter / "EngacerOS.vmdk", "efi")
    guest.rfb_port, _ = observer_port8()
    config = guest.vmx.read_text(encoding="utf-8")
    config = re.sub(r"(?m)^RemoteDisplay\.vnc\.port\s*=.*$",
                    "RemoteDisplay.vnc.port = " + json.dumps(str(guest.rfb_port)), config)
    observation = "\n".join(line for line in config.splitlines()
                            if line.startswith(("serial0.", "RemoteDisplay."))) + "\n"
    for path in starter.iterdir():
        shutil.copyfile(path, guest.folder / path.name)
    guest.vmx = guest.folder / "EngacerOS.vmx"
    config = (starter / "EngacerOS.vmx").read_text(encoding="utf-8")
    guest.vmx.write_bytes((config + observation).encode())
    captures = {}

    def capture(name):
        v.shot(guest, target, name)
        image = target / (name + ".png")
        captures[name] = dict(screenshot=image.name, sha256=hashlib.sha256(image.read_bytes()).hexdigest())

    with guest:
        v.enter(guest)
        v.enter(guest)
        v.enter(guest)
        v.tab(guest, 3)
        v.enter(guest)
        v.enter(guest)
        v.enter(guest)
        v.enter(guest)
        guest.wait("M6_INSTALL_PASS", timeout=240)
        marker = len(guest.read())
        v.enter(guest)
        guest.wait("M7_DESKTOP_READY", offset=marker, timeout=180)
        assert f"M7_DESKTOP_READY build={release['build_id']}" in guest.read()[marker:]
        assert "M9_VMWARE_SVGA_FIFO_ACTIVE" in guest.read()[marker:]
        guest.rfb.close()
        guest.rfb = None
        v.key(guest, 0xff1b)
        v.key(guest, 0xffeb)
        for char in "terminal":
            v.key(guest, ord(char))
        marker = len(guest.read())
        v.enter(guest)
        guest.wait("M7_WINDOW_OPEN app=0x0000000000000007", offset=marker)
        capture("terminal-display-before-vmware")
        marker = len(guest.read())
        for char in "display selftest":
            v.key(guest, ord(char))
        v.enter(guest)
        guest.wait("M139_DISPLAY_RECOVERY_SELFTEST_TRANSITION", offset=marker)
        assert "M139_SVGA_FRAMEBUFFER_RECOVERY" in guest.read()[marker:]
        capture("terminal-display-selftest-vmware")
        v.key(guest, 0xffeb)
        for char in "calculator":
            v.key(guest, ord(char))
        marker = len(guest.read())
        v.enter(guest)
        guest.wait("M7_WINDOW_OPEN app=0x0000000000000004", offset=marker)
        capture("terminal-display-usable-after-selftest")

    report = {key: passed[key] for key in ("build_id", "iso_sha256", "starter_sha256")}
    report.update(passed=True, captures=captures)
    (target / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
