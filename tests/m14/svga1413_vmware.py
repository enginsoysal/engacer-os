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

from vmware4 import ROOT, m, observer_port8, v

parser = argparse.ArgumentParser(description=__doc__)
FENCE_REVISIONS = ("stage13fence", "stage13diag", "stage13fsctl", "stage13signal", "stage13audit")
parser.add_argument("--image-revision", default="stage13capture", choices=("stage13capture", "stage13svga", "stage13blit", "stage13fifo", *FENCE_REVISIONS))
parser.add_argument("--windows", action="store_true")
args = parser.parse_args()
REVISION = args.image_revision


def require(condition, detail):
    if not condition:
        raise AssertionError(detail)


def identical_pixel_fraction(reference, visible):
    difference = ImageChops.difference(reference, visible)
    red, green, blue = difference.split()
    maximum = ImageChops.lighter(ImageChops.lighter(red, green), blue)
    return maximum.histogram()[0] / (difference.width * difference.height)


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
    require(match and int(match[1], 16) > 0, profile)
    v.shot(guest, out, "after-drag")
    box = (left + 24, top + 46, left + 225, top + 180)
    moved_box = tuple(value + (dy if index % 2 else dx) for index, value in enumerate(box))
    with Image.open(out / "before-drag.png") as original, Image.open(out / "after-drag.png") as moved:
        reference = original.convert("RGB").crop(box)
        require(len(reference.getcolors(10000)) > 4, 'len(reference.getcolors(10000)) > 4')
        match_ratio = identical_pixel_fraction(reference, moved.convert("RGB").crop(moved_box))
        require(match_ratio > 0.98, (match_ratio, profile))
    result = dict(completed_fifo_copies=int(match[1], 16), visible_content_match=match_ratio,
                  displacement_pixels=[dx, dy], framebuffer_pixels=[width, height])
    if REVISION in ("stage13blit", "stage13fifo", *FENCE_REVISIONS):
        elided = re.search(r"fifo_upload_elided_pixels=(0x[0-9a-f]+)", profile)
        require(elided and int(elided[1], 16) > 0, profile)
        result["framebuffer_upload_pixels_avoided"] = int(elided[1], 16)
    if REVISION in FENCE_REVISIONS:
        require("M1413_SVGA_FIFO_FENCE_ENABLED" in guest.read(), '"M1413_SVGA_FIFO_FENCE_ENABLED" in guest.read()')
        fences = re.search(r"fifo_fences=(0x[0-9a-f]+)", profile)
        require(fences and int(fences[1], 16) == int(match[1], 16), profile)
        result["device_confirmed_fences"] = int(fences[1], 16)
    return result


def verify_windows_move(guest, out, desktop_counts):
    display = guest.connect_display()
    display.key(0xffe9, True)
    display.press(0xffc1)
    display.key(0xffe9, False)
    time.sleep(0.3)
    v.key(guest, 0xffeb)
    for char in "windows apps":
        v.key(guest, ord(char))
    marker = len(guest.read())
    v.enter(guest)
    guest.wait("M7_WINDOW_OPEN app=0x0000000000000013", offset=marker)
    x = (display.width - min(display.width - 80, 940)) // 2 + 24
    y = 35 + 62
    marker = len(guest.read())
    m.guest_click10(guest, x + 80, y + 246)
    m.guest_click10(guest, x + 261, y + 360)
    guest.wait("M8_JOB_DONE code=0x0000000000000000", offset=marker, timeout=240)
    marker = len(guest.read())
    m.guest_click10(guest, x + 523, y + 214)
    guest.wait("M8_CPL3_CREATED command=0x0000000000000003", offset=marker)
    time.sleep(1)
    v.shot(guest, out, "windows-before-drag")
    before_drag = len(guest.read())
    for buttons, x, y in ((0, 260, 90), (1, 260, 90), (1, 280, 105),
                          (1, 300, 120), (0, 300, 120)):
        display.socket.sendall(struct.pack("!BBHH", 5, buttons, x, y))
        time.sleep(0.3)
    total_before = desktop_counts["completed_fifo_copies"]
    deadline = time.monotonic() + 15
    copied = 0
    while time.monotonic() < deadline:
        log = guest.read()
        totals = re.findall(r"^M9_DRAG_PROFILE[^\n]* fifo_copies=(0x[0-9a-f]+)", log[before_drag:], re.M)
        if totals:
            copied = int(totals[-1], 16) - total_before
            if copied >= 2:
                break
        time.sleep(0.1)
    (out / "windows-drag-serial.log").write_text(guest.read(), encoding="utf-8")
    v.shot(guest, out, "windows-after-drag")
    require(copied == 2, f"Expected two SVGA copies while moving the Windows window, got {copied}")
    require("M9_SVGA_QUARANTINED" not in guest.read(), "SVGA fell back before the recovery self-test")
    with Image.open(out / "windows-before-drag.png") as original, Image.open(out / "windows-after-drag.png") as moved:
        reference = original.convert("RGB").crop((105, 166, 335, 237))
        visible = moved.convert("RGB").crop((145, 196, 375, 267))
        require(len(reference.getcolors(10000)) > 4, 'len(reference.getcolors(10000)) > 4')
        match_ratio = identical_pixel_fraction(reference, visible)
        require(match_ratio > 0.98, match_ratio)
    m.guest_click10(guest, 854, 120)
    guest.wait("M8_JOB_DONE code=0x0000000000000000", offset=marker, timeout=90)
    result = dict(caller="bundled original 7-Zip File Manager",
                  completed_fifo_copies=copied, visible_content_match=match_ratio,
                  displacement_pixels=[40, 30], original_app_closed=True)
    if REVISION in FENCE_REVISIONS:
        fences = re.findall(r"^M9_DRAG_PROFILE[^\n]* fifo_fences=(0x[0-9a-f]+)", log[before_drag:], re.M)
        require(fences and int(fences[-1], 16) - desktop_counts["device_confirmed_fences"] == copied, 'fences and int(fences[-1], 16) - desktop_counts["device_confirmed_fences"] == copied')
        result["device_confirmed_fences"] = copied
    return result


def main():
    image = "EngacerOS-M14" + REVISION.upper()
    out = ROOT / "build/m14-native" / REVISION / "svga-vmware"
    if args.windows:
        out = out / "windows"
    work = out / uuid.uuid4().hex
    work.mkdir(parents=True)
    (out / "results.json").unlink(missing_ok=True)
    dist = ROOT / "dist"
    manifest = json.loads((dist / f"m14{REVISION}-build-manifest.json").read_bytes())
    starter_manifest = json.loads((dist / f"m14{REVISION}-starter-manifest.json").read_bytes())
    archive = dist / (image + "-VMware.zip")
    iso = image + ".iso"
    iso_hash = manifest["artifacts"][iso]["sha256"]
    require(starter_manifest["build_id"] == manifest["build_id"], 'starter_manifest["build_id"] == manifest["build_id"]')
    require(hashlib.sha256(archive.read_bytes()).hexdigest() == starter_manifest["sha256"], 'hashlib.sha256(archive.read_bytes()).hexdigest() == starter_manifest["sha256"]')
    with zipfile.ZipFile(archive) as bundle:
        require(hashlib.sha256(bundle.read("EngacerOS/" + iso)).hexdigest() == iso_hash, 'hashlib.sha256(bundle.read("EngacerOS/" + iso)).hexdigest() == iso_hash')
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
        require("M9_VMWARE_SVGA_FIFO_ACTIVE" in guest.read()[marker:], '"M9_VMWARE_SVGA_FIFO_ACTIVE" in guest.read()[marker:]')
        guest.rfb.close()
        guest.rfb = None
        v.key(guest, 0xff1b)
        move = verify_move(guest, out) if REVISION != "stage13capture" else None
        windows_move = verify_windows_move(guest, out, move) if args.windows else None
        v.key(guest, 0xffeb)
        for char in "terminal":
            v.key(guest, ord(char))
        marker = len(guest.read())
        v.enter(guest)
        guest.wait("M7_WINDOW_OPEN app=0x0000000000000007", offset=marker)
        v.shot(guest, out, "before-recovery")
        serial = guest.read()
        recovery = "device-timeout" if "M139_SVGA_FRAMEBUFFER_RECOVERY" in serial else "simulated-timeout"
        if recovery == "simulated-timeout":
            marker = len(serial)
            for char in "display selftest":
                v.key(guest, ord(char))
            v.enter(guest)
            guest.wait("M139_DISPLAY_RECOVERY_SELFTEST_TRANSITION", offset=marker)
            require("M139_SVGA_FRAMEBUFFER_RECOVERY" in guest.read()[marker:], '"M139_SVGA_FRAMEBUFFER_RECOVERY" in guest.read()[marker:]')
        else:
            require("M9_SVGA_QUARANTINED timeout" in serial, '"M9_SVGA_QUARANTINED timeout" in serial')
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

    require(v.old.v.inventory() == before, 'v.old.v.inventory() == before')
    report = dict(passed=True, build_id=manifest["build_id"], iso_sha256=iso_hash,
                  starter_sha256=starter_manifest["sha256"], profile="VMware SVGA, UEFI",
                  svga_fifo_active=True, simulated_completion_timeout=recovery=="simulated-timeout",
                  recovery_trigger=recovery,
                  recovered_to_framebuffer=True, calculator_opened_after_recovery=True,
                  existing_vm_inventory_unchanged=True)
    if move is not None:
        report["accelerated_desktop_move"] = move
    if windows_move is not None:
        report["accelerated_windows_window_move"] = windows_move
    (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
