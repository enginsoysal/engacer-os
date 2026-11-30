"""Capture native M14.11 matching-ISO offline boot recovery tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-offline-recovery-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-offline-recovery")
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

    path = "/Users/Owner/Documents/Welcome.txt"
    original = ui.s.s.document(disk, path)
    recovery = ui.guest(work / "offline", disk, resolution=(1280, 800), ram=128)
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
        c.wizard(guest, pointer, 50500)
        capture(guest, "offline-startup-options")
        c.wizard(guest, pointer, 50)
        capture(guest, "offline-recovery-menu")
        c.wizard(guest, pointer, 80)
        capture(guest, "offline-repair-target")
        c.wizard(guest, pointer, 100)
        c.wizard(guest, pointer, 2)
        capture(guest, "offline-repair-review")
        marker = c.wizard(guest, pointer, 2)
        guest.wait("M6_MAINTENANCE_PASS", marker, timeout=240)
        pointer.drain()
        capture(guest, "offline-repair-success")

    assert ui.s.s.document(disk, path) == original
    boot = ui.guest(work / "disk-only", disk, media="installed", ready="M7_DESKTOP_READY",
                    resolution=(1280, 800), ram=128)
    ui.s.normal_boot(boot, work / "offline" / "vars.fd")
    with boot as guest:
        assert "M7_DESKTOP_READY build=" + baseline["build_id"] in guest.log()
        ui.Pointer(guest).drain()
        capture(guest, "offline-repair-disk-only", installed=True)

    report.update(passed=True, disk_only_boot=True,
                  preserved_document_sha256=hashlib.sha256(original).hexdigest())
    (target / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
