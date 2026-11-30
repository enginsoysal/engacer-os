"""Capture setup and disk boot of the handbook's Lab edition with a data package."""
import hashlib
import json
import os
from pathlib import Path
import sys


def main():
    edition_root = Path(sys.argv[1]).resolve()
    target = Path(sys.argv[2]).resolve()
    target.mkdir(parents=True, exist_ok=True)
    os.environ["ENGACER12_IMAGE"] = "EngacerOS-M14LAB"
    sys.path[:0] = [str(edition_root / "tests" / name) for name in ("m12", "m13")]
    import ui
    import components as controls
    import taskbar_observe as desktop
    import capture14

    capture14.bind(ui)
    metadata = json.loads(ui.manifest_path12().read_bytes())
    edition = metadata["distribution"]
    assert edition["id"] == "engacer-lab"
    assert "calculator" not in edition["desktop"]["applications"] and not edition["desktop"]["calculator"]
    build_id = metadata["build_id"]
    iso_sha256 = hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
    assert iso_sha256 == metadata["artifacts"]["EngacerOS-M14LAB.iso"]["sha256"]
    work = ui.q.new_work("m1411-handbook-lab")
    disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    captures = {}

    def capture(guest, name, installed=False):
        ui.Pointer(guest).drain()
        guest.qmp("stop")
        try:
            ui.raw_shot(guest, target, name, installed)
        finally:
            guest.qmp("cont")
        path = target / (name + ".png")
        captures[name] = dict(screenshot=path.name, sha256=hashlib.sha256(path.read_bytes()).hexdigest())

    with ui.guest(work / "install", disk, resolution=(1280, 800), ram=128) as guest:
        pointer = ui.Pointer(guest)
        pointer.drain()
        capture(guest, "distro-lab-setup")
        for action in (2, 50011, 2, 100, 2, 2, 2):
            controls.wizard(guest, pointer, action)
        marker = controls.wizard(guest, pointer, 2)
        guest.wait("M6_INSTALL_PASS", marker, timeout=240)
        marker = controls.wizard(guest, pointer, 84)
        guest.wait("M7_DESKTOP_READY build=" + build_id, marker, timeout=180)
        capture(guest, "distro-lab-desktop", installed=True)
        (target / "install.log").write_text(guest.log(), encoding="utf-8")

    for number in (1, 2):
        boot = ui.guest(work / f"disk-{number}", disk, media="installed",
                        ready="M7_DESKTOP_READY", resolution=(1280, 800), ram=128)
        ui.s.normal_boot(boot, work / "install" / "vars.fd")
        with boot as guest:
            assert "M7_DESKTOP_READY build=" + build_id in guest.log()
            pointer = ui.Pointer(guest)
            pointer.drain()
            controls.key(guest, "esc")
            if number == 1:
                desktop.close_all(guest, pointer)
                desktop.launch(guest, pointer, "files", 1)
                pointer.desktop(94, True)
                assert "/Users/Owner/Documents/LabGuide.txt" in desktop.f.entries(guest)
            else:
                pointer.desktop(0, True)
                pointer.desktop(42004, True)
                controls.type_text(guest, "calculator")
            capture(guest, f"distro-lab-disk-boot-{number}", installed=True)
            (target / f"disk-boot-{number}.log").write_text(guest.log(), encoding="utf-8")

    document = ui.s.s.document(disk, "/Users/Owner/Documents/LabGuide.txt")
    assert document == b"Engacer Lab starter document.\n"
    report = dict(passed=True, package_document_sha256=hashlib.sha256(document).hexdigest(), build_id=build_id, iso_sha256=iso_sha256,
                  edition={key: edition[key] for key in ("id", "name", "welcome", "version")},
                  disk_only_boots=2, captures=captures)
    (target / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
