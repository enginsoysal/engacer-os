"""Capture native M14.11 Terminal display self-test under QEMU SVGA tasks."""
import hashlib
import json
import os
from pathlib import Path

from handbook_apps1411 import ROOT, c, clone, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-svga-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-svga")
    captures = {}
    report = dict(build_id=baseline["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=proof["source_sha256"], captures=captures)

    boot = ui.guest(work / "desktop", disk, media="installed", ready="M7_DESKTOP_READY",
                    resolution=(1920, 1080), ram=512)
    vga = next(i for i, argument in enumerate(boot.args) if argument.startswith("VGA,"))
    boot.args[vga] = "vmware-svga"
    ui.s.normal_boot(boot)
    with boot as guest:
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "terminal", 7)
        marker = len(guest.log())
        c.type_text(guest, "display selftest")
        c.key(guest, "ret")
        pointer.drain()
        report["simulated_timeout_transition"] = "M139_DISPLAY_RECOVERY_SELFTEST_TRANSITION" in guest.log()[marker:]
        guest.qmp("stop")
        try:
            ui.raw_shot(guest, target, "terminal-display-selftest", True)
        finally:
            guest.qmp("cont")
        path = target / "terminal-display-selftest.png"
        captures["terminal-display-selftest"] = dict(screenshot=path.name, sha256=hashlib.sha256(path.read_bytes()).hexdigest())

    (target / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("Display result captured with simulated transition =", report["simulated_timeout_transition"])


if __name__ == "__main__":
    main()
