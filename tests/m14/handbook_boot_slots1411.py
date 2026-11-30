"""Capture native M14.11 matching-ISO boot-slot update and rollback."""
import hashlib
import json
import os
import struct
import zlib
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-boot-slots-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-boot-slots")
    captures = {}
    report = dict(build_id=baseline["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=proof["source_sha256"], captures=captures)

    def capture(guest, name, installed=False):
        guest.qmp("stop")
        try:
            ui.raw_shot(guest, target, name, installed)
        finally:
            guest.qmp("cont")
        path = target / (name + ".png")
        captures[name] = dict(screenshot=path.name, sha256=hashlib.sha256(path.read_bytes()).hexdigest())
        print(f"Captured {name}", flush=True)


    def active_slot():
        with disk.open("rb") as stream:
            stream.seek(41 * 512)
            records = [stream.read(512), stream.read(512)]
        valid = [record for record in records if record[:8] == b"ENGINEI6"
                 and struct.unpack_from("<I", record, 72)[0] == 2
                 and struct.unpack_from("<I", record, 508)[0] == zlib.crc32(record[:508])]
        latest = max(valid, key=lambda record: struct.unpack_from("<Q", record, 80)[0])
        assert latest[24:56].decode() == baseline["build_id"]
        return struct.unpack_from("<I", latest, 76)[0]

    path = "/Users/Owner/Documents/Welcome.txt"
    original = ui.s.s.document(disk, path)
    initial = active_slot()
    slots = [initial]
    for name, operation, expected in (("update", 81, initial ^ 1), ("rollback", 82, initial)):
        recovery = ui.guest(work / name, disk, resolution=(1280, 800), ram=128)
        wait_for = recovery.wait

        def wait_with_override(marker, after=0, timeout=90):
            if marker == recovery.ready:
                wait_for("M115_RECOVERY_WINDOW", after, timeout)
                ui.h.key(recovery, "esc")
                wait_for("M75_SETUP_OVERRIDE", after, 10)
            return wait_for(marker, after, timeout)

        recovery.wait = wait_with_override
        with recovery as guest:
            pointer = ui.Pointer(guest)
            pointer.drain()
            for action in (50500, 50, operation, 100, 2):
                c.wizard(guest, pointer, action)
            capture(guest, "offline-slot-" + name + "-review")
            marker = c.wizard(guest, pointer, 2)
            guest.wait("M6_MAINTENANCE_PASS", marker, timeout=240)
            pointer.drain()
            capture(guest, "offline-slot-" + name + "-success")
        slots.append(active_slot())
        assert slots[-1] == expected
        assert ui.s.s.document(disk, path) == original

    boot = ui.guest(work / "disk-only", disk, media="installed", ready="M7_DESKTOP_READY",
                    resolution=(1280, 800), ram=128)
    ui.s.normal_boot(boot, work / "rollback" / "vars.fd")
    with boot as guest:
        assert "M7_DESKTOP_READY build=" + baseline["build_id"] in guest.log()
        ui.Pointer(guest).drain()
        capture(guest, "offline-slot-rollback-disk-only", installed=True)

    report.update(passed=True, disk_only_boot=True, observed_slots=slots,
                  preserved_document_sha256=hashlib.sha256(original).hexdigest())
    (target / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
