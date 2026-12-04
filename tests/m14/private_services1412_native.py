"""Verify private background service ownership on an installed M14 image."""
import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path
import sys
import time
import replay7

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--image-revision", default="stage12final",
                    choices=("stage12final", "stage13job"))
revision = parser.parse_args().image_revision
artifact_revision = "EngacerOS-M14" + revision.upper()
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE2", artifact_revision),
                             ("EngacerOS-M14STAGE7", artifact_revision),
                             ("m14stage7", "m14" + revision)))
sys.meta_path.insert(0, replay7.ReplayLoader())
from inspect_native2 import ROOT, StoppedDisk, c, clone, f, library, output, t, ui
from managed1411_native import notification_probe



def main():
    stage = ROOT / "build/m14-native" / revision
    out = stage / "private-services"
    out.mkdir(parents=True, exist_ok=True)
    c.OUT = out
    meta = json.loads(ui.manifest_path12().read_text(encoding="utf-8"))
    baseline = json.loads((stage / "compact/results.json").read_text(encoding="utf-8"))
    assert baseline["passed"] and baseline["build_id"] == meta["build_id"]
    original = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{revision}-compact"
                / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, original, "m14-private-services-" + revision)
    product = "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"
    second = "/Applications/Windows/{A23B657D-838B-4C9B-8F9D-386E50C1A76B}"
    package = "npp.8.9.9.1.Installer.x64.msi"
    download = "/Users/Owner/Downloads/" + package
    volume_lib = library(("remove",))
    notify_dll, notify_app = notification_probe(out)

    def boot(name):
        vm = ui.guest(work / name, disk, media="installed", ready="M7_DESKTOP_READY",
                      resolution=(1920, 1080), ram=512)
        ui.s.normal_boot(vm)
        return vm

    def desktop(guest):
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "windows apps", 19)
        return pointer

    def select(guest, pointer, path):
        row = f.entries(guest)[path]["index"]
        for _ in range(128):
            if any(control[5] == 55000 + row for control in f.controls(guest)):
                pointer.desktop(55000 + row, True)
                return
            pointer.desktop(54023, True)
        raise AssertionError("Picker path missing: " + path)

    def action(guest, pointer, control, expected_exit=0, timeout=300):
        start = len(guest.log())
        pointer.desktop(control, True, settle=False)
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            log = guest.log()[start:]
            if "M8_JOB_FAILED" in log or "M8_JOB_DONE" in log:
                break
            time.sleep(.1)
        else:
            raise TimeoutError(guest.log()[start:][-1500:])
        pointer.drain()
        status, message, console = output(guest)
        assert status[2] == expected_exit, (status, message, console)
        return console

    def choose_product(guest, pointer, root):
        pointer.desktop(12208, True)
        entries = f.entries(guest)
        roots = sorted((path for path in (product, second) if path in entries),
                       key=lambda path: entries[path]["index"])
        pointer.desktop(12200 + roots.index(root), True)

    def run_service(guest, pointer, root, persisted):
        choose_product(guest, pointer, root)
        pointer.desktop(12301, True)
        leaf = "service-reopen.exe" if persisted else "service-client.exe"
        select(guest, pointer, root + "/" + leaf)
        console = action(guest, pointer, 54011)
        assert console.count("M1411_PRIVATE_SCM_DISPATCH_PASS") == 2, console
        assert "M1411_PRIVATE_SCM_REGISTRATION_PASS" in console, console
        assert "M1411_LOCAL_COM_BROKER_PASS" in console, console
        return console

    def run_background_service(guest, pointer, root, verb):
        choose_product(guest, pointer, root)
        pointer.desktop(12301, True)
        select(guest, pointer, root + "/service-" + verb + ".exe")
        console = action(guest, pointer, 54011)
        marker = "M1411_BACKGROUND_SERVICE_STARTED" if verb == "start" else "M1411_BACKGROUND_SERVICE_STOPPED"
        assert marker in console, console
        return console

    volume = StoppedDisk(disk, volume_lib)
    try:
        package_path = Path(os.environ["LOCALAPPDATA"]) / "EngacerOS/Research/M14/0" / package
        volume.put(download, package_path.read_bytes())
    finally:
        volume.close()
    with boot("framework-pair-install") as guest:
        pointer = desktop(guest)
        pointer.desktop(12001, True)
        action(guest, pointer, 12003, timeout=600)
        assert product + "/product.bin" in f.entries(guest)
        pointer.desktop(12013, True)
        assert c.flag(guest, "picker12") == 9
        pointer.desktop(54019, True)
        c.key(guest, "ctrl", "a")
        c.type_text(guest, "/Users/Owner/Downloads")
        c.key(guest, "ret")
        pointer.drain()
        select(guest, pointer, download)
        pointer.desktop(54011, True)
        assert "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" in action(guest, pointer, 12000)
        pointer.desktop(12001, True)
        action(guest, pointer, 12003, timeout=600)
        assert second + "/product.bin" in f.entries(guest)
    volume = StoppedDisk(disk, volume_lib)
    try:
        assert volume_lib.v6_remove(ctypes.byref(volume.volume), (product + "/7z.dll").encode()) == 0
        for root in (product, second):
            for leaf in ("service-probe.exe", "service-client.exe", "service-reopen.exe",
                         "service-start.exe", "service-stop.exe", "com-server.exe"):
                volume.put(root + "/" + leaf, notify_app)
            volume.put(root + "/ComFixture.dll", notify_dll)
    finally:
        volume.close()
    with boot("private-services-run") as guest:
        pointer = desktop(guest)
        pair = {"app_a_service": run_service(guest, pointer, product, False),
                "app_b_service": run_service(guest, pointer, second, False)}
        drain_idle = pointer.drain
        def drain_edges():
            deadline = time.monotonic() + 30
            while time.monotonic() < deadline:
                if (not ui.integer(guest, "mouse_dirty", True)
                        and ui.integer(guest, "mouse_head11", True) == ui.integer(guest, "mouse_tail11", True)
                        and ui.integer(guest, "head", True) == ui.integer(guest, "tail", True)):
                    return
                time.sleep(.025)
            raise TimeoutError("Guest did not consume its queued input")
        pointer.drain = drain_edges
        try:
            pair["simultaneous_services"] = [
                run_background_service(guest, pointer, product, "start"),
                run_background_service(guest, pointer, second, "start"),
                run_background_service(guest, pointer, product, "stop"),
            ]
        finally:
            pointer.drain = drain_idle
        choose_product(guest, pointer, product)
        pointer.desktop(12302, True)
        marker = len(guest.log())
        pointer.desktop(12003, True, settle=False)
        staging = "Staging and checking original application files."
        guest.wait(staging, marker, timeout=360)
        guest.qmp("stop")
        maintenance = product + "/.EngacerMSI/maintenance"
        entries = f.entries(guest)
        assert any(path.startswith(maintenance + "/") for path in entries)
        assert second + "/product.bin" in entries
        pair["interrupted_app_a_repair"] = staging
        try:
            guest.qmp("quit")
        except (EOFError, OSError):
            pass
    with boot("private-services-repair-recovery") as guest:
        pointer = desktop(guest)
        pair["app_a_service_after_interruption"] = run_service(guest, pointer, product, True)
        pair["app_b_service_after_interruption"] = run_service(guest, pointer, second, True)
        choose_product(guest, pointer, product)
        pointer.desktop(12302, True)
        pair["app_a_repair_retry"] = action(guest, pointer, 12003, timeout=600)
        pair["app_a_service_after_repair"] = run_service(guest, pointer, product, True)
        pair["app_b_background_after_repair"] = run_background_service(guest, pointer, second, "start")
        choose_product(guest, pointer, product)
        pointer.desktop(12002, True)
        action(guest, pointer, 12003, timeout=600)
        assert not any(path == product or path.startswith(product + "/") for path in f.entries(guest))
        pair["app_b_service_still_running_after_removal"] = run_background_service(
            guest, pointer, second, "stop")
    with boot("private-services-reboot") as guest:
        pointer = desktop(guest)
        pair["app_b_service_after_reboot"] = run_service(guest, pointer, second, True)
    report = {"passed": True, "source_commit": meta["source_commit"], "build_id": meta["build_id"],
              "iso_sha256": baseline["iso_sha256"],
              "observer_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
              "fixture_sha256": hashlib.sha256(notify_app).hexdigest(),
              "owned_fixture": work.name, "service_ownership": pair}
    (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
