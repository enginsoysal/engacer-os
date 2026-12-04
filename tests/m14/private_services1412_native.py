"""Verify private background service ownership on an installed M14 image."""
import argparse
import ctypes
import hashlib
import io
import json
import os
from pathlib import Path
import sys
import struct
import time
import wave
import replay7

parser = argparse.ArgumentParser(description=__doc__)
audio_revisions = ("stage13job", "stage13device")
parser.add_argument("--image-revision", default="stage12final",
                    choices=("stage12final", *audio_revisions))
parser.add_argument("--audio", action="store_true", help="Verify both apps can output PCM through QEMU HDA")
args = parser.parse_args()
revision = args.image_revision
if args.audio and revision not in audio_revisions:
    parser.error("--audio requires the M14.13 development image")
artifact_revision = "EngacerOS-M14" + revision.upper()
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE2", artifact_revision),
                             ("EngacerOS-M14STAGE7", artifact_revision),
                             ("m14stage7", "m14" + revision)))
sys.meta_path.insert(0, replay7.ReplayLoader())
from inspect_native2 import ROOT, StoppedDisk, c, clone, f, library, output, t, ui
from managed1411_native import notification_probe
from audio1413_build import build as build_audio


def audio_sample(left, right):
    buffer = io.BytesIO()
    with wave.open(buffer, "wb") as stream:
        stream.setparams((2, 2, 48000, 0, "NONE", "not compressed"))
        period = b"".join(struct.pack("<hh", sign * left, sign * right)
                          for sign in ([1] * 24 + [-1] * 24))
        stream.writeframes(period * 600)
    return buffer.getvalue()


def audio_result(path, expected):
    raw = path.read_bytes()
    assert raw[:4] == b"RIFF" and raw[8:16] == b"WAVEfmt " and raw[36:40] == b"data"
    assert struct.unpack_from("<IHHIIHH", raw, 16) == (16, 1, 2, 48000, 192000, 4, 16)
    counts = dict.fromkeys(expected, 0)
    for left, right in struct.iter_unpack("<hh", raw[44:]):
        if abs(left) > 500 and abs(right - 2 * left) <= 8 and "7-Zip" in counts:
            counts["7-Zip"] += 1
        if abs(right) > 500 and abs(left + 2 * right) <= 8 and "Notepad++" in counts:
            counts["Notepad++"] += 1
    assert all(frames >= 12000 for frames in counts.values()), counts
    return {"sha256": hashlib.sha256(raw).hexdigest(), "matching_pcm_frames": counts}



def main():
    stage = ROOT / "build/m14-native" / revision
    out = stage / ("private-services-audio" if args.audio else "private-services")
    out.mkdir(parents=True, exist_ok=True)
    c.OUT = out
    meta = json.loads(ui.manifest_path12().read_text(encoding="utf-8"))
    baseline = json.loads((stage / "compact/results.json").read_text(encoding="utf-8"))
    assert baseline["passed"] and baseline["build_id"] == meta["build_id"]
    original = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{revision}-compact"
                / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, original, "m14-app-services-" + revision)
    product = "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"
    second = "/Applications/Windows/{A23B657D-838B-4C9B-8F9D-386E50C1A76B}"
    package = "npp.8.9.9.1.Installer.x64.msi"
    download = "/Users/Owner/Downloads/" + package
    volume_lib = library(("remove",))
    notify_dll, notify_app = notification_probe(out)
    audio = build_audio(out / "audio", standalone=True).read_bytes() if args.audio else None

    def boot(name):
        extra = []
        if args.audio and name != "framework-pair-install":
            extra = ["-audiodev", f"wav,id=audio1413,path={work / (name + '.wav')},out.frequency=48000,out.channels=2,out.format=s16",
                     "-device", "ich9-intel-hda,id=hda1413",
                     "-device", "hda-duplex,bus=hda1413.0,audiodev=audio1413"]
        vm = ui.guest(work / name, disk, media="installed", ready="M7_DESKTOP_READY",
                      resolution=(1920, 1080), ram=512, extra=extra)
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

    def play(guest, pointer, root):
        choose_product(guest, pointer, root)
        pointer.desktop(12301, True)
        select(guest, pointer, root + "/audio-probe.exe")
        marker = len(guest.log())
        console = action(guest, pointer, 54011)
        assert "M1413_AUDIO_CALLER_PASS" in console, console
        log = guest.log()[marker:]
        assert log.count("M74_AUDIO_HDA_PLAYING") == 1, log
        assert log.count("M74_AUDIO_FINISHED") == 1, log

    def drain_edges(guest):
        deadline = time.monotonic() + 30
        while time.monotonic() < deadline:
            if (not ui.integer(guest, "mouse_dirty", True)
                    and ui.integer(guest, "mouse_head11", True) == ui.integer(guest, "mouse_tail11", True)
                    and ui.integer(guest, "head", True) == ui.integer(guest, "tail", True)):
                return
            time.sleep(.025)
        raise TimeoutError("Guest did not consume its queued input")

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
        if audio:
            for root, (left, right) in ((product, (3000, 6000)), (second, (6000, -3000))):
                volume.put(root + "/audio-probe.exe", audio)
                volume.put(root + "/Audio1413.wav", audio_sample(left, right))
    finally:
        volume.close()
    with boot("private-services-run") as guest:
        pointer = desktop(guest)
        pair = {"app_a_service": run_service(guest, pointer, product, False),
                "app_b_service": run_service(guest, pointer, second, False)}
        if audio:
            play(guest, pointer, product)
            play(guest, pointer, second)
        drain_idle = pointer.drain
        pointer.drain = lambda: drain_edges(guest)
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
        drain_idle = pointer.drain
        pointer.drain = lambda: drain_edges(guest)
        try:
            choose_product(guest, pointer, product)
            pointer.desktop(12002, True)
            action(guest, pointer, 12003, timeout=600)
            assert not any(path == product or path.startswith(product + "/") for path in f.entries(guest))
            pair["app_b_service_still_running_after_removal"] = run_background_service(
                guest, pointer, second, "stop")
        finally:
            pointer.drain = drain_idle
        if audio:
            play(guest, pointer, second)
    with boot("private-services-reboot") as guest:
        pointer = desktop(guest)
        pair["app_b_service_after_reboot"] = run_service(guest, pointer, second, True)
        if audio:
            play(guest, pointer, second)
    report = {"passed": True, "source_commit": meta["source_commit"], "build_id": meta["build_id"],
              "iso_sha256": baseline["iso_sha256"],
              "observer_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
              "fixture_sha256": hashlib.sha256(notify_app).hexdigest(),
              "owned_fixture": work.name, "service_ownership": pair}
    if audio:
        report["hda_playback"] = {
            "app_ids": {"7-Zip": product.rsplit("/", 1)[1], "Notepad++": second.rsplit("/", 1)[1]},
            "fixture_sha256": hashlib.sha256(audio).hexdigest(),
            "both_before_repair": audio_result(work / "private-services-run.wav", ("7-Zip", "Notepad++")),
            "after_removal": audio_result(work / "private-services-repair-recovery.wav", ("Notepad++",)),
            "after_reboot": audio_result(work / "private-services-reboot.wav", ("Notepad++",)),
        }
    (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
