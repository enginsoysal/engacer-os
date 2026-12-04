"""Exercise the native SVGA timeout recovery on M14.13 in VMware."""
import hashlib
import json
import re
import shutil
import uuid
import zipfile

from vmware4 import ROOT, observer_port8, v

REVISION = "stage13capture"


def main():
    image = "EngacerOS-M14" + REVISION.upper()
    out = ROOT / "build/m14-native" / REVISION / "svga-vmware"
    work = out / uuid.uuid4().hex
    work.mkdir(parents=True)
    dist = ROOT / "dist"
    manifest = json.loads((dist / f"m14{REVISION}-build-manifest.json").read_bytes())
    starter_manifest = json.loads((dist / f"m14{REVISION}-starter-manifest.json").read_bytes())
    archive = dist / (image + "-VMware.zip")
    iso = image + ".iso"
    iso_hash = manifest["artifacts"][iso]["sha256"]
    assert starter_manifest["build_id"] == manifest["build_id"]
    assert hashlib.sha256(archive.read_bytes()).hexdigest() == starter_manifest["sha256"]
    with zipfile.ZipFile(archive) as bundle:
        assert hashlib.sha256(bundle.read("EngacerOS/" + iso)).hexdigest() == iso_hash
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
    before = v.old.v.inventory()

    with guest:
        for index in range(7):
            if index == 3:
                v.tab(guest, 3)
            v.enter(guest)
        guest.wait("M6_INSTALL_PASS", timeout=240)
        marker = len(guest.read())
        v.enter(guest)
        guest.wait("M7_DESKTOP_READY build=" + manifest["build_id"], offset=marker, timeout=180)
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
        v.shot(guest, out, "before-recovery")
        marker = len(guest.read())
        for char in "display selftest":
            v.key(guest, ord(char))
        v.enter(guest)
        guest.wait("M139_DISPLAY_RECOVERY_SELFTEST_TRANSITION", offset=marker)
        assert "M139_SVGA_FRAMEBUFFER_RECOVERY" in guest.read()[marker:]
        v.shot(guest, out, "framebuffer-recovery")
        v.key(guest, 0xffeb)
        for char in "calculator":
            v.key(guest, ord(char))
        marker = len(guest.read())
        v.enter(guest)
        guest.wait("M7_WINDOW_OPEN app=0x0000000000000004", offset=marker)
        v.shot(guest, out, "desktop-after-recovery")
        log = guest.read()
        (out / "serial.log").write_text(log, encoding="utf-8")

    assert v.old.v.inventory() == before
    report = dict(passed=True, build_id=manifest["build_id"], iso_sha256=iso_hash,
                  starter_sha256=starter_manifest["sha256"], profile="VMware SVGA, UEFI",
                  svga_fifo_active=True, simulated_completion_timeout=True,
                  recovered_to_framebuffer=True, calculator_opened_after_recovery=True,
                  existing_vm_inventory_unchanged=True)
    (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
