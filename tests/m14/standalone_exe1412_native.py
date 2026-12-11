"""Install an original standalone x64 EXE on the standard M14.12 ISO."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import sys
import time

import replay7

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("installer", type=Path)
    parser.add_argument("--remove", action="store_true")
    parser.add_argument("--interrupt", action="store_true")
    terminal_test = parser.add_mutually_exclusive_group()
    terminal_test.add_argument("--restart-required", action="store_true")
    terminal_test.add_argument("--cancel-staged", action="store_true")
    parser.add_argument("--image-revision", default="stage12",
                        choices=("stage12", "stage12restart", "stage12cancel", "stage12final", "stage12private"))
    args = parser.parse_args()
    revision = args.image_revision
    os.environ["ENGACER12_IMAGE"] = "EngacerOS-M14" + revision.upper()
    installer = args.installer.read_bytes()
    source_digest = hashlib.sha256(installer).digest()
    replay7.REPLACEMENTS += [("EngacerOS-M14STAGE7", os.environ["ENGACER12_IMAGE"]),
                             ("m14stage7", "m14" + revision)]
    sys.meta_path.insert(0, replay7.ReplayLoader())
    from fixture1 import library
    from original_window_trace4 import views, wait_for
    from window144_native import StoppedDisk, c, clone, f, t, task, ui

    stage = ROOT / "build/m14-native" / revision
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    meta = json.loads(ui.manifest_path12().read_text())
    assert baseline["passed"] and baseline["build_id"] == meta["build_id"]
    home = Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{revision}-compact"
    work, disk, _ = clone(ui, home / baseline["owned_fixture"] / "owned.img", "m1412-standalone-exe")
    out = stage / "standalone-exe"
    out.mkdir(parents=True, exist_ok=True)
    c.OUT = out
    download = "/Users/Owner/Downloads/" + args.installer.name
    volume = StoppedDisk(disk, library())
    try:
        volume.put(download, installer)
    finally:
        volume.close()

    def start(name):
        guest = ui.guest(work / name, disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(guest)
        return guest

    def open_windows_apps(guest):
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "windows apps", 19)
        return pointer

    def choose_row(guest, pointer, path):
        row = 55000 + f.entries(guest)[path]["index"]
        for _ in range(128):
            if any(control[5] == row for control in f.controls(guest)):
                pointer.desktop(row, True)
                return
            pointer.desktop(54023, True)
        raise AssertionError(f"Missing picker row: {path}")

    def start_setup(guest):
        pointer = open_windows_apps(guest)
        pointer.desktop(12013, True)
        pointer.desktop(54019, True)
        c.key(guest, "ctrl", "a")
        c.type_text(guest, "/Users/Owner/Downloads")
        c.key(guest, "ret")
        pointer.drain()
        choose_row(guest, pointer, download)
        pointer.desktop(54011, True)
        marker = len(guest.log())
        pointer.desktop(12000, True, settle=False)
        guest.wait("M8_JOB_DONE", marker, 120)
        pointer.desktop(12001, True)
        marker = len(guest.log())
        pointer.desktop(12003, True, settle=False)
        return marker, pointer

    if args.restart_required:
        with start("standalone-restart-required") as guest:
            marker, _ = start_setup(guest)
            guest.wait(f"M8_JOB_FAILED code=0x{3010:016x}", marker, 120)
            address, size = ui.symbol("info8", installed=True)
            assert b"Setup requires a Windows restart." in ui.memory(guest, address, min(size, 512))
        with start("standalone-restart-cold") as guest:
            entries = f.entries(guest)
            assert download in entries
            assert not any(path.startswith("/Applications/Windows/{") for path in entries)
        report = dict(passed=True, build_id=meta["build_id"], source_commit=meta["source_commit"],
                      iso_sha256=baseline["iso_sha256"], installer_sha256=source_digest.hex(),
                      restart_status=3010, staged_setup_discarded_after_disk_only_boot=True)
        (out / "restart-results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(report, indent=2))
        return

    if args.cancel_staged:
        with start("standalone-cancel-staged") as guest:
            marker, pointer = start_setup(guest)
            guest.wait("M8_CPL3_CREATED", marker)
            deadline = time.monotonic() + 90
            while not any(path.endswith(".pending/Drive/restart.txt") for path in f.entries(guest)):
                assert time.monotonic() < deadline, "Missing staged setup file"
                assert "M8_JOB_FAILED" not in guest.log()[marker:], guest.log()[marker:]
                time.sleep(0.1)
            pointer.desktop(12008, True)
            guest.wait(f"M8_JOB_FAILED code=0x{1223:016x}", marker, 30)
            assert not any(path.startswith("/Applications/Windows/{") for path in f.entries(guest))
        with start("standalone-cancel-cold") as guest:
            entries = f.entries(guest)
            assert download in entries
            assert not any(path.startswith("/Applications/Windows/{") for path in entries)
        report = dict(passed=True, build_id=meta["build_id"], source_commit=meta["source_commit"],
                      iso_sha256=baseline["iso_sha256"], installer_sha256=source_digest.hex(),
                      staged_file_observed_before_cancel=True, staged_setup_absent_after_disk_only_boot=True)
        (out / "cancel-results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(report, indent=2))
        return

    def setup(guest):
        marker, pointer = start_setup(guest)
        guest.wait("M8_CPL3_CREATED", marker)
        window = wait_for(guest, lambda: next((view for view in views(guest) if view["visible"]
                          and not view["parent"] and "7-Zip" in view["title"]), None), 90)

        def button_for(label):
            return wait_for(guest, lambda: next((view for view in views(guest)
                              if view["visible"] and view["enabled"] and view["parent"] == window["handle"]
                              and view["title"].replace("&", "").casefold() == label), None), 360)

        def click(label):
            button = button_for(label)
            left, top, _, _ = window["bounds"]
            x, y, width, height = button["bounds"]
            pointer.logical(left + 1 + x + width // 2, top + 40 + y + height // 2, installed=True)

        click("install")
        return marker, click, button_for

    if args.interrupt:
        with start("standalone-interrupt") as guest:
            _, _, button_for = setup(guest)
            button_for("close")
            entries = f.entries(guest)
            assert any(".pending/Drive/7-Zip/7z.exe" in path for path in entries)
            assert not any(path.endswith("/product.bin") for path in entries)
            guest.qmp("stop")

    with start("standalone-install") as guest:
        marker, click, _ = setup(guest)
        assert not any(path.endswith("/product.bin") for path in f.entries(guest))
        click("close")
        guest.wait("M8_JOB_DONE code=0x0000000000000000", marker, 120)
        entries = f.entries(guest)
        root, = (path.rsplit("/", 1)[0] for path in entries if path.endswith("/product.bin")
                 and path.startswith("/Applications/Windows/{"))
        payload, = (path for path in entries if path.startswith(root + "/.Engacer/Setup/")
                    and path.endswith("/Drive/7-Zip/7z.exe"))
        published = payload.split("/Drive/", 1)[0]

    cached = ui.s.s.document(disk, published + "/source.exe", len(installer))
    assert hashlib.sha256(cached).digest() == source_digest
    with start("standalone-cold-launch") as guest:
        pointer = open_windows_apps(guest)
        pointer.desktop(12208, True)
        pointer.desktop(12200, True)
        pointer.desktop(12301, True)
        locations = (root + "/.Engacer", root + "/.Engacer/Setup", published,
                     published + "/Drive", published + "/Drive/7-Zip")
        for location in locations:
            choose_row(guest, pointer, location)
            pointer.desktop(54011, True)
        choose_row(guest, pointer, payload)
        output = task(guest, pointer, 54011)
        assert any(marker + 'image: 7z.exe' in output for marker in ('Mapped PE ', 'Mapped original ')) and "7-Zip" in output, output

    if args.remove:
        with start("standalone-remove") as guest:
            pointer = open_windows_apps(guest)
            pointer.desktop(12208, True)
            pointer.desktop(12200, True)
            pointer.desktop(12002, True)
            pointer.desktop(12003, True)
            assert not any(path == root or path.startswith(root + "/") for path in f.entries(guest))
        with start("standalone-cold-remove") as guest:
            entries = f.entries(guest)
            assert not any(path == root or path.startswith(root + "/") for path in entries)
            assert download in entries

    report = dict(passed=True, build_id=meta["build_id"], source_commit=meta["source_commit"],
                  iso_sha256=baseline["iso_sha256"], app=root, installer_sha256=source_digest.hex(),
                  private_cached_source_matches=True, standalone_x64_started_after_disk_only_boot=True)
    if args.remove:
        report["standalone_removal_persisted_after_disk_only_boot"] = True
    if args.interrupt:
        report["standalone_install_retried_after_disk_only_boot"] = True
    (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
