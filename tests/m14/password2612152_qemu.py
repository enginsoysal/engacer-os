"""Exercise Accounts via normal QEMU input and independently verify disk records."""
import ctypes
import hashlib
import json
import os
import secrets
import struct
from contextlib import contextmanager

os.environ["ENGACER12_IMAGE"] = "EngacerOS-M14R2612152"

from dll261205_qemu import ROOT, StoppedDisk, install_system, library, ui
from access_fixtures16 import clone
from focus_ownership import View
import taskbar_observe as desktop

PASSWORD = "/System/Settings/owner-password.bin"
ACCOUNT_OPEN, CURRENT, NEW, REPEAT, SAVE = range(60320, 60325)
RANDOM_CPU = "max,x2apic=off"
FAULT = {"event": "write_aio", "iotype": "write", "errno": 5, "once": False, "immediately": True}


def new_password():
    return secrets.token_hex(9)


def record(disk):
    return ui.s.s.document(disk, PASSWORD, limit=60)


def verify_record(data, password):
    assert len(data) == 60 and password.encode() not in data
    magic, version, rounds, salt, verifier = struct.unpack("<III16s32s", data)
    assert (magic, version, rounds) == (0x32575045, 1, 600000)
    assert salt != bytes(16)
    assert secrets.compare_digest(verifier, hashlib.pbkdf2_hmac("sha256", password.encode(), salt, rounds))
    return salt


@contextmanager
def boot(work, disk, out, phase, build_id, *, fault=None, cpu=RANDOM_CPU):
    guest = ui.guest(work / phase, disk, media="installed", ready="M7_DESKTOP_READY",
                     ram=128, resolution=(1280, 800), extra=["-cpu", cpu], fault=fault)
    ui.s.normal_boot(guest)
    try:
        with guest as g:
            assert "M7_DESKTOP_READY build=" + build_id in g.log()
            yield g
    finally:
        (out / (phase + ".log")).write_text(guest.log(), encoding="utf-8")


def accounts(g):
    pointer = ui.Pointer(g)
    pointer.drain()
    window = desktop.launch(g, pointer, "settings", 3)
    pointer.desktop(59003, True)
    pointer.desktop(ACCOUNT_OPEN, True)
    return pointer, window["slot"]


def submit(g, pointer, slot, password, repeat, current=None):
    if current is not None:
        pointer.desktop(CURRENT, True)
        desktop.c.type_text(g, current)
    pointer.desktop(NEW, True)
    desktop.c.type_text(g, password)
    pointer.desktop(REPEAT, True)
    desktop.c.type_text(g, repeat)
    pointer.desktop(SAVE, True)
    address, size = ui.symbol("apps", installed=True)
    message = ui.memory(g, address + slot * (size // 8) + ctypes.sizeof(View) + 256, 96)
    return message.split(b"\0", 1)[0].decode()


def main():
    out = ROOT / "build/m14-native/2612-15-2"
    out.mkdir(parents=True, exist_ok=True)
    manifest = json.loads(ui.manifest_path12().read_text())
    sha = hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
    assert manifest["build_revision"] == "r2612152"
    assert manifest["artifacts"][ui.IMAGE12 + ".iso"]["sha256"] == sha
    work = ui.q.new_work("m2612-15-2-accounts")
    disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    first, second, unrelated = (new_password() for _ in range(3))
    assert len({first, second, unrelated}) == 3
    report = dict(passed=False, build_id=manifest["build_id"], source_commit=manifest["source_commit"],
                  iso_sha256=sha, checks=[])
    try:
        install_system(work, disk, out)
        install = (out / "install.log").read_text()
        assert "M6_INSTALL_PASS" in install and "M7_DESKTOP_READY build=" + manifest["build_id"] in install
        with boot(work, disk, out, "set", manifest["build_id"]) as g:
            pointer, slot = accounts(g)
            assert submit(g, pointer, slot, first, unrelated) == "The new password entries do not match."
            assert PASSWORD not in desktop.f.entries(g)
            assert submit(g, pointer, slot, first, first) == "Password saved."
            # Capture only the cleared fields and success message, never raw input.
            desktop.c.OUT=out
            desktop.c.shot(g, "password-saved")
        initial = record(disk)
        first_salt = verify_record(initial, first)
        report["checks"].append("Mismatched confirmation was rejected; first save independently matched PBKDF2")
        print("Initial password set and raw disk verified", flush=True)

        with boot(work, disk, out, "change", manifest["build_id"]) as g:
            pointer, slot = accounts(g)
            assert submit(g, pointer, slot, second, second, unrelated) == "The current password is incorrect."
            assert submit(g, pointer, slot, second, second, first) == "Password saved."
        changed = record(disk)
        assert changed != initial and verify_record(changed, second) != first_salt
        report["checks"].append("After reboot the wrong current password was rejected and change used a fresh salt")
        print("Changed password persisted with a fresh salt", flush=True)

        with boot(work, disk, out, "write-fault", manifest["build_id"], fault=FAULT) as g:
            pointer, slot = accounts(g)
            assert submit(g, pointer, slot, unrelated, unrelated, first) == "The current password is incorrect."
            assert submit(g, pointer, slot, unrelated, unrelated, second) == "The password could not be saved."
        assert record(disk) == changed
        report["checks"].append("After reboot the old password failed, the new one reached the faulted write, and the old record bytes stayed intact")
        print("Old password refused and actual disk-write failure preserved the verifier", flush=True)

        bad_work, bad_disk, _ = clone(ui, disk, "m2612-15-2-bad-record")
        corrupt = changed[:4] + struct.pack("<I", 99) + changed[8:]
        volume = StoppedDisk(bad_disk, library())
        try:
            volume.put(PASSWORD, corrupt)
        finally:
            volume.close()
        with boot(bad_work, bad_disk, out, "bad-record", manifest["build_id"]) as g:
            accounts(g)
            assert SAVE not in {row[5] for row in desktop.f.controls(g)}
            assert NEW not in {row[5] for row in desktop.f.controls(g)}
        assert record(bad_disk) == corrupt and record(disk) == changed
        report["checks"].append("A corrupt record with a valid filesystem CRC disabled editing on a disposable clone")
        print("Corrupt record rejected without overwriting it", flush=True)
        for log in out.glob("*.log"):
            data = log.read_bytes()
            assert all(value.encode() not in data for value in (first, second, unrelated))
        report["checks"].append("Serial logs contain none of the random test passwords")
        report["passed"] = True
    finally:
        (out / "release-acceptance.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report), flush=True)


if __name__ == "__main__":
    main()
