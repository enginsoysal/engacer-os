"""Exercise the native SVGA timeout recovery on M14.13 in VMware."""
import argparse
import hashlib
import json
import re
import shutil
import struct
import time
import uuid
import zipfile

from PIL import Image, ImageChops

from vmware4 import ROOT, observer_port8, v

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--image-revision", default="stage13capture", choices=("stage13capture", "stage13svga", "stage13blit"))
REVISION = parser.parse_args().image_revision


def verify_move(guest, out):
    display = guest.connect_display()
    width, height = display.width, display.height
    window_width = 1080 if width > 1200 else width - 112
    window_height = 720 if height > 900 else height - 100
    left = (width - window_width) // 2
    top = (height - 60 - window_height) // 2
    grab_x, grab_y = left + 220, top + 18
    dx, dy = 36, 24
    # Dismiss the first-start overlay with its visible primary button.
    welcome_x = width // 2 + 202
    welcome_y = (height - 60) // 2 + 162
    for buttons in (0, 1, 0):
        display.socket.sendall(struct.pack("!BBHH", 5, buttons, welcome_x, welcome_y))
        time.sleep(0.2)
    v.shot(guest, out, "before-drag")
    marker = len(guest.read())
    for buttons, x, y in ((0, grab_x, grab_y), (1, grab_x, grab_y),
                          (1, grab_x + dx // 2, grab_y + dy // 2),
                          (1, grab_x + dx, grab_y + dy), (0, grab_x + dx, grab_y + dy)):
        display.socket.sendall(struct.pack("!BBHH", 5, buttons, x, y))
        time.sleep(0.3)
    guest.wait("M9_DRAG_PROFILE", offset=marker, timeout=15)
    profile = next(line for line in guest.read()[marker:].splitlines() if line.startswith("M9_DRAG_PROFILE"))
    match = re.search(r"fifo_copies=(0x[0-9a-f]+)", profile)
    assert match and int(match[1], 16) > 0, profile
    v.shot(guest, out, "after-drag")
    box = (left + 24, top + 46, left + 225, top + 180)
    moved_box = tuple(value + (dy if index % 2 else dx) for index, value in enumerate(box))
    with Image.open(out / "before-drag.png") as original, Image.open(out / "after-drag.png") as moved:
        reference = original.convert("RGB").crop(box)
        assert len(reference.getcolors(10000)) > 4
        difference = ImageChops.difference(reference, moved.convert("RGB").crop(moved_box)).convert("L")
        match_ratio = difference.histogram()[0] / (difference.width * difference.height)
        assert match_ratio > 0.98, (match_ratio, profile)
    result = dict(completed_fifo_copies=int(match[1], 16), visible_content_match=match_ratio,
                  displacement_pixels=[dx, dy], framebuffer_pixels=[width, height])
    if REVISION == "stage13blit":
        elided = re.search(r"fifo_upload_elided_pixels=(0x[0-9a-f]+)", profile)
        assert elided and int(elided[1], 16) > 0, profile
        result["framebuffer_upload_pixels_avoided"] = int(elided[1], 16)
    return result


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
        move = verify_move(guest, out) if REVISION != "stage13capture" else None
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
    if move is not None:
        report["accelerated_desktop_move"] = move
    (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
