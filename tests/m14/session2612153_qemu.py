"""Exercise the actual desktop sign-in gate on the exact 2612.15.3 ISO."""
import ctypes
import hashlib
import json
import os
from pathlib import Path
import secrets
import struct
import subprocess
import sys
from contextlib import contextmanager

EXPORT = "--make-2612152-record" in sys.argv
os.environ["ENGACER12_IMAGE"] = "EngacerOS-M14R2612152" if EXPORT else "EngacerOS-M14R2612153"

from dll261205_qemu import ROOT, StoppedDisk, install_system, library, ui
from access_fixtures16 import clone
from focus_ownership import View
import taskbar_observe as desktop

PASSWORD = "/System/Settings/owner-password.bin"
ACCOUNT_OPEN, CURRENT, NEW, REPEAT, SAVE = range(60320, 60325)
RANDOM_CPU = "max,x2apic=off"
SIGNED_IN = "M2612153_SIGN_IN_ACCEPTED"
SIGN_IN = "M2612153_SIGN_IN_REQUIRED"
LOCKED = "M2612153_SESSION_LOCKED"
UNLOCKED = "M2612153_SESSION_UNLOCKED"
REJECTED = "M2612153_AUTH_REJECTED"
THROTTLED = "M2612153_AUTH_THROTTLED"


def new_password():
    return secrets.token_hex(9)


def manifest_and_digest():
    manifest = json.loads(ui.manifest_path12().read_text())
    sha = hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
    assert manifest["artifacts"][ui.IMAGE12 + ".iso"]["sha256"] == sha
    return manifest, sha


@contextmanager
def boot(work, disk, out, phase, build_id, ready="M7_DESKTOP_READY"):
    guest = ui.guest(work / phase, disk, media="installed", ready=ready,
                     ram=128, resolution=(1280, 800), extra=["-cpu", RANDOM_CPU])
    ui.s.normal_boot(guest)
    try:
        with guest as g:
            assert "ENGINE_OS_KERNEL_ENTRY build=" + build_id in g.log()
            yield g
    finally:
        (out / (phase + ".log")).write_text(guest.log(), encoding="utf-8")


def accounts(g, pointer):
    window = desktop.launch(g, pointer, "settings", 3)
    pointer.desktop(59003, True)
    pointer.desktop(ACCOUNT_OPEN, True)
    return window["slot"]


def submit_settings(g, pointer, slot, password, current=None):
    if current is not None:
        pointer.desktop(CURRENT, True)
        desktop.c.type_text(g, current)
    for action in (NEW, REPEAT):
        pointer.desktop(action, True)
        desktop.c.type_text(g, password)
    pointer.desktop(SAVE, True)
    address, size = ui.symbol("apps", installed=True)
    message = ui.memory(g, address + slot * (size // 8) + ctypes.sizeof(View) + 256, 96)
    assert message.split(b"\0", 1)[0] == b"Password saved."


def export_old_record(output):
    password = sys.stdin.readline().rstrip("\n")
    assert len(password) == 18 and all(k in "0123456789abcdef" for k in password)
    manifest, sha = manifest_and_digest()
    assert manifest["build_revision"] == "r2612152"
    work = ui.q.new_work("m2612-15-3-import")
    disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    install_system(work, disk, output)
    with boot(work, disk, output, "password-setup", manifest["build_id"]) as g:
        pointer = ui.Pointer(g)
        pointer.drain()
        slot = accounts(g, pointer)
        submit_settings(g, pointer, slot, password)
    data = ui.s.s.document(disk, PASSWORD, limit=60)
    magic, version, rounds, salt, verifier = struct.unpack("<III16s32s", data)
    assert (magic, version, rounds) == (0x32575045, 1, 600000)
    assert verifier == hashlib.pbkdf2_hmac("sha256", password.encode(), salt, rounds)
    # The disposable verifier is retained only in the ignored test directory.
    (output / "compatibility-record.bin").write_bytes(data)
    (output / "compatibility-source.json").write_text(json.dumps(
        dict(source_iso_sha256=sha, build_id=manifest["build_id"], generated_in_accounts=True),
        indent=2) + "\n", encoding="utf-8")


def inject(disk, data):
    volume = StoppedDisk(disk, library())
    try:
        volume.put(PASSWORD, data)
    finally:
        volume.close()


def power_menu(g, pointer):
    if not desktop.c.flag(g, "launcher"):
        pointer.desktop(0, True)
    pointer.desktop(42019, True)
    return desktop.menu_rows(g)


def expect_gate(g, *, startup):
    assert not desktop.f.controls(g), "A hidden desktop control is still registered"
    assert desktop.c.flag(g, "raw_suspended1413", 4) == 1
    if startup:
        assert desktop.records(g) == [] and "M7_DESKTOP_READY" not in g.log()


def attempt(g, password, pointer=None):
    at = len(g.log())
    desktop.c.type_text(g, password)
    if pointer is None:
        desktop.c.key(g, "ret")
    else:
        address = ui.symbol("model", installed=True)[0]
        width, height = struct.unpack("<II", ui.memory(g, address + 240, 8))
        panel_width = width - 32 if width < 520 else 488
        pointer.logical((width - panel_width) // 2 + 98, (height - 272) // 2 + 187, True)
        pointer.drain()
    return at


def bypass_inputs(g, pointer):
    desktop.c.key(g, "esc")
    desktop.c.key(g, "alt", "tab")
    desktop.c.key(g, "meta_l")
    pointer.logical(50, 770, True)
    pointer.drain()
    desktop.c.type_text(g, "discard")
    desktop.c.key(g, "esc")


def editor(g, slot):
    address, size = ui.symbol("apps", installed=True)
    data = ui.memory(g, address + slot * (size // 8), ctypes.sizeof(View))
    return View.from_buffer_copy(data)


def main():
    out = ROOT / "build/m14-native/2612-15-3"
    out.mkdir(parents=True, exist_ok=True)
    manifest, sha = manifest_and_digest()
    assert manifest["build_revision"] == "r2612153"
    previous, changed, wrong = (new_password() for _ in range(3))
    assert len({previous, changed, wrong}) == 3
    work = ui.q.new_work("m2612-15-3-session")
    disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    build_id = manifest["build_id"]
    report = dict(passed=False, build_id=build_id, source_commit=manifest["source_commit"],
                  iso_sha256=sha, checks=[])
    try:
        install_system(work, disk, out)
        install = (out / "install.log").read_text()
        assert "M6_INSTALL_PASS" in install and "M7_DESKTOP_READY build=" + build_id in install
        with boot(work, disk, out, "unconfigured", build_id) as g:
            pointer = ui.Pointer(g)
            pointer.drain()
            assert SIGN_IN not in g.log()
            assert not any(row["label"] == "Lock" for row in power_menu(g, pointer))
        report["checks"].append("Fresh install boots directly and exposes no Lock action without a password")
        print("Fresh installation reaches the desktop without a password", flush=True)

        previous_out = out / "2612-15-2"
        previous_out.mkdir(exist_ok=True)
        subprocess.run([sys.executable, __file__, "--make-2612152-record", str(previous_out)],
                       input=previous + "\n", text=True, check=True, timeout=360)
        imported = (previous_out / "compatibility-record.bin").read_bytes()
        (previous_out / "compatibility-record.bin").unlink()
        report["compatibility_source"] = json.loads((previous_out / "compatibility-source.json").read_text())
        inject(disk, imported)
        report["checks"].append("Imported an unchanged verifier generated through Accounts on the exact 2612.15.2 ISO")

        desktop.c.OUT=out
        with boot(work, disk, out, "sign-in", build_id, SIGN_IN) as g:
            pointer = ui.Pointer(g)
            pointer.drain()
            expect_gate(g, startup=True)
            desktop.c.shot(g, "sign-in")
            bypass_inputs(g, pointer)
            expect_gate(g, startup=True)
            at = attempt(g, wrong)
            g.wait(REJECTED, at)
            at = attempt(g, "x")
            g.wait(THROTTLED, at)
            expect_gate(g, startup=True)
            at = attempt(g, previous)
            g.wait(SIGNED_IN, at)
            g.wait("M7_DESKTOP_READY build=" + build_id, at)
            assert desktop.c.flag(g, "raw_suspended1413", 4) == 0
            report["checks"].append("Sign-in hid all apps, blocked shortcuts and clicks, rejected a wrong password, throttled retry, and accepted the original password")
            print("Sign-in gate and negative controls passed", flush=True)

            editor_window = desktop.launch(g, pointer, "text editor", 2)
            slot = editor_window["slot"]
            desktop.c.type_text(g, "unsaved draft")
            draft = editor(g, slot)
            assert bytes(draft.text) == b"unsaved draft" and draft.dirty
            rows = power_menu(g, pointer)
            row, = [index for index, item in enumerate(rows) if item["label"] == "Lock" and item["enabled"]]
            pointer.desktop(32000 + row, True)
            assert LOCKED in g.log()
            expect_gate(g, startup=False)
            desktop.c.shot(g, "locked")
            bypass_inputs(g, pointer)
            expect_gate(g, startup=False)
            at = attempt(g, wrong)
            g.wait(REJECTED, at)
            expect_gate(g, startup=False)
            at = attempt(g, previous, pointer)
            g.wait(UNLOCKED, at)
            editor_window_after = next(w for w in desktop.records(g) if w["slot"] == slot)
            draft_after = editor(g, slot)
            assert bytes(draft_after.text) == bytes(draft.text) and draft_after.dirty
            assert editor_window_after["token"] == editor_window["token"]
            assert desktop.c.flag(g, "raw_suspended1413", 4) == 0
            report["checks"].append("Lock blocked shortcuts, click and typing; wrong unlock failed; correct unlock restored the same unsaved editor")
            print("Lock and unlock preserved the unsaved document and blocked desktop input", flush=True)

            slot = accounts(g, pointer)
            submit_settings(g, pointer, slot, changed, current=previous)
        with boot(work, disk, out, "changed", build_id, SIGN_IN) as g:
            expect_gate(g, startup=True)
            at = attempt(g, previous)
            g.wait(REJECTED, at)
            expect_gate(g, startup=True)
            at = attempt(g, changed)
            g.wait(SIGNED_IN, at)
            g.wait("M7_DESKTOP_READY build=" + build_id, at)
        report["checks"].append("After changing the password and rebooting, the previous password failed and the new one signed in")
        print("Changed password enforced on cold startup", flush=True)

        bad_work, bad_disk, _ = clone(ui, disk, "m2612-15-3-bad-record")
        saved = ui.s.s.document(disk, PASSWORD, limit=60)
        inject(bad_disk, saved[:4] + struct.pack("<I", 99) + saved[8:])
        with boot(bad_work, bad_disk, out, "bad-record", build_id, SIGN_IN) as g:
            pointer = ui.Pointer(g)
            pointer.drain()
            bypass_inputs(g, pointer)
            attempt(g, changed)
            expect_gate(g, startup=True)
            assert SIGNED_IN not in g.log()
            desktop.c.shot(g, "invalid-record")
        assert ui.s.s.document(disk, PASSWORD, limit=60) == saved
        report["checks"].append("A corrupt versioned verifier with a valid filesystem checksum kept startup locked")
        print("Corrupt verifier failed closed", flush=True)
        for log in out.rglob("*.log"):
            data = log.read_bytes()
            assert all(value.encode() not in data for value in (previous, changed, wrong))
        report["passed"] = True
    finally:
        (out / "release-acceptance.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report), flush=True)


if __name__ == "__main__":
    if EXPORT:
        export_old_record(Path(sys.argv[2]))
    else:
        main()
