"""Capture M14.11 setup refusal and write failure on a new disposable QEMU disk."""
import hashlib
import json

from handbook_apps1411 import ROOT, c, ui


def main():
    target = ROOT / "build/m14-native/stage11/handbook-setup-errors-captures"
    target.mkdir(exist_ok=True)
    release = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    build_id = release["build_id"]
    iso_sha256 = hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
    assert iso_sha256 == release["iso_sha256"]
    work = ui.q.new_work("m1411-handbook-setup-errors")

    captures = {}

    def capture(guest, name, installed=False):
        guest.qmp("stop")
        try:
            ui.raw_shot(guest, target, name, installed)
        finally:
            guest.qmp("cont")
        path = target / (name + ".png")
        captures[name] = dict(screenshot=path.name, sha256=hashlib.sha256(path.read_bytes()).hexdigest())
        print(f"Captured {name}", flush=True)


    small = ui.q.sparse_disk(work / "small.img", 256 * 1024**2)
    with ui.guest(work / "small", small, resolution=(1280, 800), ram=128) as guest:
        pointer = ui.Pointer(guest)
        pointer.drain()
        for action in (2, 50011, 2):
            c.wizard(guest, pointer, action)
        pointer.drain()
        capture(guest, "setup-target-too-small")

    disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    fault = {"event": "write_aio", "errno": 5, "once": True, "immediately": True}
    with ui.guest(work / "fault", disk, resolution=(1280, 800), ram=128, fault=fault) as guest:
        pointer = ui.Pointer(guest)
        pointer.drain()
        for action in (2, 50011, 2, 100, 2, 2, 2):
            c.wizard(guest, pointer, action)
        marker = c.wizard(guest, pointer, 2)
        guest.wait("M6_INSTALL_FAILED", marker, timeout=180)
        assert "M6_INSTALL_PASS" not in guest.log()
        pointer.drain()
        capture(guest, "setup-write-failed")
        c.wizard(guest, pointer, 50)
        pointer.drain()
        capture(guest, "setup-write-failure-details")

    report = dict(passed=True, build_id=build_id, iso_sha256=iso_sha256, captures=captures)
    (target / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
