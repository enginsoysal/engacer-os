"""Capture each stock M14.11 installer page on a new disposable QEMU disk."""
import hashlib
import json

from handbook_apps1411 import ROOT, c, ui


def main():
    target = ROOT / "build/m14-native/stage11/handbook-setup-captures"
    target.mkdir(exist_ok=True)
    release = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    build_id = release["build_id"]
    iso_sha256 = hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
    assert iso_sha256 == release["iso_sha256"]
    work = ui.q.new_work("m1411-handbook-setup")
    disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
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

    installer = ui.guest(work / "install", disk, resolution=(1280, 800), ram=128)
    drive = next(i for i, argument in enumerate(installer.args) if argument.startswith("if=none,id=target,"))
    installer.args[drive] += ",bps_wr=1048576"
    with installer as guest:
        pointer = ui.Pointer(guest)
        pointer.drain()
        capture(guest, "setup-stock-welcome")
        for action, name in (
            (2, "setup-stock-input"), (50011, None), (2, "setup-stock-disk"),
            (100, "setup-stock-disk-selected"), (2, "setup-stock-apps"),
            (2, "setup-stock-style"), (2, "setup-stock-review"),
        ):
            c.wizard(guest, pointer, action)
            if name:
                pointer.drain()
                capture(guest, name)
        marker = len(guest.log())
        guest.qmp("send-key", {"keys": [{"type": "qcode", "data": "ret"}], "hold-time": 50})
        guest.wait("M6_PROGRESS 0x0000000000000019", marker, timeout=180)
        capture(guest, "setup-stock-installing")
        guest.wait("M6_INSTALL_PASS", marker, timeout=240)
        pointer.drain()
        capture(guest, "setup-stock-ready")
        marker = c.wizard(guest, pointer, 84)
        guest.wait("M7_DESKTOP_READY build=" + build_id, marker, timeout=180)
        ui.Pointer(guest).drain()
        capture(guest, "setup-stock-first-start", installed=True)

    report = dict(passed=True, build_id=build_id, iso_sha256=iso_sha256, captures=captures)
    (target / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
