"""Verify actual relative pointer movement and durable Settings on an installed ISO."""
import argparse
import ctypes
import hashlib
import json
import os
import struct
from contextlib import contextmanager

parser = argparse.ArgumentParser()
parser.add_argument("--expect-inert-motion", action="store_true")
args = parser.parse_args()
revision = "r2612155inert" if args.expect_inert_motion else "r2612155"
os.environ["ENGACER12_IMAGE"] = "EngacerOS-M14R2612155INERT" if args.expect_inert_motion else "EngacerOS-M14R2612155"

from dll261205_qemu import ROOT, StoppedDisk, install_system, library, ui
from focus_ownership import View
import taskbar_observe as desktop

PREFERENCE = "/System/Settings/pointer-speed.bin"
MAGIC = 0x31525045
SLOW, NORMAL, FAST = 1, 2, 3
ACTIONS = {SLOW: 59023, NORMAL: 59024, FAST: 59025}
# Include single-count movement in both axes, then exercise reverse movement.
OUTBOUND = ((1, 1),) * 4 + ((20, -12), (40, -24))
INBOUND = ((-1, -1),) * 4 + ((-20, 12), (-40, 24))


class MotionMismatch(AssertionError):
    def __init__(self, speed, expected, observed):
        super().__init__(f"Pointer speed {speed}: expected {expected}, observed {observed}")
        self.speed, self.expected, self.observed = speed, expected, observed


def value(guest, name):
    address, size = ui.symbol(name, installed=True)
    return int.from_bytes(ui.memory(guest, address, size), "little")


def position(guest):
    return value(guest, "mouse_x"), value(guest, "mouse_y")


def send_motion(guest, dx, dy):
    guest.qmp("input-send-event", {"events": [
        {"type": "rel", "data": {"axis": "x", "value": dx}},
        {"type": "rel", "data": {"axis": "y", "value": dy}},
    ]})


class Pointer(ui.Pointer):
    """Navigate ordinary guest UI at each gain using measured cursor coordinates."""

    def __init__(self, guest, speed):
        super().__init__(guest)
        self.speed = speed

    def move(self, x, y):
        for _ in range(40):
            px, py = position(self.guest)
            tolerance = int(self.speed == FAST)
            if abs(x - px) <= tolerance and abs(y - py) <= tolerance:
                self.x, self.y = px, py
                return
            dx = max(-80, min(80, round((x - px) * 2 / self.speed)))
            dy = max(-80, min(80, round((y - py) * 2 / self.speed)))
            send_motion(self.guest, dx, dy)
            self.drain()
        raise AssertionError(f"Pointer did not reach {(x, y)}")


def displacement(guest, pointer, speed, packets):
    start = position(guest)
    for dx, dy in packets:
        send_motion(guest, dx, dy)
        pointer.drain()
    end = position(guest)
    observed = tuple(after - before for before, after in zip(start, end))
    expected = tuple(sum(axis) * speed // 2 for axis in zip(*packets))
    if observed != expected:
        raise MotionMismatch(speed, expected, observed)
    return observed


def exercise_motion(guest, pointer, speed):
    # Clamp at the top-left to clear any fractional remainder from UI navigation.
    for _ in range(40):
        if position(guest) == (0, 0):
            break
        send_motion(guest, -80, -80)
        pointer.drain()
    assert position(guest) == (0, 0)
    send_motion(guest, -2, -2)
    pointer.drain()
    # Even deltas put the pointer well inside the display with a known phase.
    for _ in range(4):
        send_motion(guest, 80, 60)
        pointer.drain()
    assert position(guest) == (160 * speed, 120 * speed)
    return {
        "outbound": displacement(guest, pointer, speed, OUTBOUND),
        "inbound": displacement(guest, pointer, speed, INBOUND),
    }


def open_input(guest, pointer):
    window = desktop.launch(guest, pointer, "settings", 3)
    pointer.desktop(61200, True)
    desktop.c.type_text(guest, "pointer speed")
    pointer.desktop(61212, True)
    return window["slot"]


def notice(guest, slot):
    address, size = ui.symbol("apps", installed=True)
    offset = slot * (size // 8) + ctypes.sizeof(View) + 256
    return ui.memory(guest, address + offset, 96).split(b"\0", 1)[0].decode()


def choose_speed(guest, pointer, slot, speed, succeeds=True):
    pointer.desktop(ACTIONS[speed], True)
    if succeeds:
        assert notice(guest, slot) == "Pointer speed saved."
        pointer.speed = speed
    else:
        assert notice(guest, slot) == "Pointer speed could not be saved. The previous setting is kept."


def edge_click(guest, pointer, slot):
    pointer.desktop(59000, True)
    control_x, control_y, _, height, *_ = desktop.c.control(guest, 59001)
    address, _ = ui.symbol("settings_page13", installed=True)
    y = control_y + height // 2
    assert value(guest, "scale73") == 2
    for target, expected_page in ((control_x - 1, 0), (control_x, 1)):
        pointer.move(target, y)
        assert position(guest) == (target, y)
        assert (value(guest, "cursor9_x"), value(guest, "cursor9_y")) == (target, y)
        pointer.click(target, y)
        pointer.drain()
        assert ui.memory(guest, address + slot, 1)[0] == expected_page
    return True


@contextmanager
def boot(work, disk, out, phase, build_id):
    guest = ui.guest(work / phase, disk, media="installed", ready="M7_DESKTOP_READY",
                     ram=128, resolution=(1280, 800))
    ui.s.normal_boot(guest)
    try:
        with guest as running:
            assert "ENGINE_OS_KERNEL_ENTRY build=" + build_id in running.log()
            yield running
    finally:
        (out / (phase + ".log")).write_text(guest.log(), encoding="utf-8")


def block_preference_write(disk):
    # A directory at the exact record path gives a real volume write error.
    # This fixture is prepared offline on the owned disk after persistence checks.
    lib = library(("remove",))
    volume = StoppedDisk(disk, lib)
    try:
        assert lib.v6_remove(ctypes.byref(volume.volume), PREFERENCE.encode()) == 0
        volume.mkdir(PREFERENCE)
    finally:
        volume.close()


def main():
    out = ROOT / "build/m14-native/2612-15-5" / ui.IMAGE12
    out.mkdir(parents=True, exist_ok=True)
    desktop.c.OUT = out
    manifest = json.loads(ui.manifest_path12().read_text())
    sha = hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
    assert manifest["artifacts"][ui.IMAGE12 + ".iso"]["sha256"] == sha
    assert manifest["build_revision"] == revision
    work = ui.q.new_work("m2612-15-5-" + revision)
    disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    report = dict(passed=False, build_id=manifest["build_id"], source_commit=manifest["source_commit"],
                  iso_sha256=sha, checks={}, outbound_input=OUTBOUND, inbound_input=INBOUND)
    checks = report["checks"]
    try:
        install_system(work, disk, out)
        install = (out / "install.log").read_text()
        assert "M6_INSTALL_PASS" in install and "M7_DESKTOP_READY build=" + manifest["build_id"] in install
        with boot(work, disk, out, "settings", manifest["build_id"]) as guest:
            pointer = Pointer(guest, NORMAL)
            pointer.drain()
            checks["default"] = exercise_motion(guest, pointer, NORMAL)
            slot = open_input(guest, pointer)
            checks["found_via_search"] = True
            choose_speed(guest, pointer, slot, SLOW)
            if args.expect_inert_motion:
                try:
                    displacement(guest, pointer, SLOW, OUTBOUND)
                except MotionMismatch as error:
                    assert error.observed == checks["default"]["outbound"]
                    checks["mutation_detected"] = str(error)
                else:
                    raise AssertionError("Inert speed build passed the real motion check")
            else:
                checks["slow"] = exercise_motion(guest, pointer, SLOW)
                choose_speed(guest, pointer, slot, NORMAL)
                checks["normal"] = exercise_motion(guest, pointer, NORMAL)
                checks["click_edge"] = edge_click(guest, pointer, slot)
                pointer.desktop(59002, True)
                choose_speed(guest, pointer, slot, FAST)
                checks["fast"] = exercise_motion(guest, pointer, FAST)
                desktop.c.shot(guest, "pointer-speed-settings")

        record = ui.s.s.document(disk, PREFERENCE, limit=8)
        assert struct.unpack("<II", record) == (MAGIC, SLOW if args.expect_inert_motion else FAST)
        checks["saved_record"] = record.hex()
        if not args.expect_inert_motion:
            with boot(work, disk, out, "cold-boot", manifest["build_id"]) as guest:
                pointer = Pointer(guest, FAST)
                pointer.drain()
                checks["cold_boot"] = exercise_motion(guest, pointer, FAST)
                assert checks["cold_boot"] == checks["fast"]
                open_input(guest, pointer)
                desktop.c.shot(guest, "pointer-speed-cold-boot")
            block_preference_write(disk)
            with boot(work, disk, out, "save-error", manifest["build_id"]) as guest:
                pointer = Pointer(guest, NORMAL)
                pointer.drain()
                slot = open_input(guest, pointer)
                choose_speed(guest, pointer, slot, FAST, succeeds=False)
                checks["failed_save"] = exercise_motion(guest, pointer, NORMAL)
                assert checks["failed_save"] == checks["normal"]
        report["passed"] = True
    finally:
        (out / "release-acceptance.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report), flush=True)


if __name__ == "__main__":
    main()
