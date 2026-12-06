"""Verify private background service ownership on an installed M14 image."""
import argparse
import ctypes
import hashlib
import io
import json
import os
from pathlib import Path
import re
import sys
import struct
import time
import wave
import replay7

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--image-revision", default="stage12final",
                    help="Installed M14.12 baseline or isolated M14.13 development revision")
parser.add_argument("--source-commit", help="Require the ISO manifest to identify this Git commit")
mode = parser.add_mutually_exclusive_group()
mode.add_argument("--audio", action="store_true", help="Verify both apps can output PCM through QEMU HDA")
mode.add_argument("--gpu", action="store_true", help="Verify independent VirGL render targets")
parser.add_argument("--audio-contention", action="store_true", help="Exercise exclusive HDA ownership across two AppIds")
parser.add_argument("--remove-active-gpu-service", action="store_true",
                    help="Verify removal is blocked until app A's service stops")
parser.add_argument("--reinstall-with-live-gpu-peer", action="store_true",
                    help="Reinstall A while B retains its GPU context")
args = parser.parse_args()
if args.reinstall_with_live_gpu_peer and not args.remove_active_gpu_service:
    parser.error("--reinstall-with-live-gpu-peer requires --remove-active-gpu-service")
if args.remove_active_gpu_service and not args.gpu:
    parser.error("--remove-active-gpu-service requires --gpu")
if args.audio_contention and not args.audio:
    parser.error("--audio-contention requires --audio")
revision = args.image_revision
is_stage13 = re.fullmatch(r"stage13[a-z0-9]{0,8}", revision)
if revision != "stage12final" and not is_stage13:
    parser.error("--image-revision requires stage12final or an M14.13 development revision")
if (args.audio or args.gpu) and not is_stage13:
    parser.error("The device probe requires an M14.13 development revision")
artifact_revision = "EngacerOS-M14" + revision.upper()
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE2", artifact_revision),
                             ("EngacerOS-M14STAGE7", artifact_revision),
                             ("m14stage7", "m14" + revision)))
sys.meta_path.insert(0, replay7.ReplayLoader())
from inspect_native2 import ROOT, StoppedDisk, c, clone, f, library, output, t, ui
from managed1411_native import notification_probe
from audio1413_build import build as build_audio


def audio_sample(left, right, periods=600):
    buffer = io.BytesIO()
    with wave.open(buffer, "wb") as stream:
        stream.setparams((2, 2, 48000, 0, "NONE", "not compressed"))
        period = b"".join(struct.pack("<hh", sign * left, sign * right)
                          for sign in ([1] * 24 + [-1] * 24))
        stream.writeframes(period * periods)
    return buffer.getvalue()


def audio_result(path, expected, contention=False):
    raw = path.read_bytes()
    if not (raw[:4] == b"RIFF" and raw[8:16] == b"WAVEfmt " and raw[36:40] == b"data"):
        raise AssertionError('Acceptance check failed: raw[:4] == b"RIFF" and raw[8:16] == b"WAVEfmt " and raw[36:40] == b"data"')
    if not (struct.unpack_from("<IHHIIHH", raw, 16) == (16, 1, 2, 48000, 192000, 4, 16)):
        raise AssertionError('Acceptance check failed: struct.unpack_from("<IHHIIHH", raw, 16) == (16, 1, 2, 48000, 192000, 4, 16)')
    counts = dict.fromkeys(expected, 0)
    for left, right in struct.iter_unpack("<hh", raw[44:]):
        if abs(left) > 500 and abs(right - 2 * left) <= 8 and "7-Zip" in counts:
            counts["7-Zip"] += 1
        if abs(right) > 500 and abs(left + 2 * right) <= 8 and "Notepad++" in counts:
            counts["Notepad++"] += 1
    if not (all(frames >= 12000 for frames in counts.values())):
        raise AssertionError(counts)
    pcm = raw[44:]
    exact = {}
    for name, channels in (("7-Zip", (3000, 6000)), ("Notepad++", (6000, -3000))):
        signal = audio_sample(*channels)[44:]
        start = pcm.find(signal)
        if name in expected:
            if start < 0 or start % 4:
                raise AssertionError(f"Exact PCM missing for {name}")
            exact[name] = len(signal) // 4
        elif start >= 0:
            raise AssertionError(f"Unexpected complete stream for {name}")
    result = {"sha256": hashlib.sha256(raw).hexdigest(),
              "matching_pcm_frames": counts, "exact_pcm_frames": exact}
    if contention:
        owner = audio_sample(1500, 1500, periods=250)[44:]
        owner_start = pcm.find(owner)
        second_start = pcm.find(audio_sample(6000, -3000)[44:])
        if owner_start < 0 or owner_start % 4 or second_start <= owner_start:
            raise AssertionError("Owner PCM was missing or played after the second app")
        result["owner_pcm_prefix_before_second_app_frames"] = len(owner) // 4
    return result



def main():
    stage = ROOT / "build/m14-native" / revision
    out = stage / ("private-services-gpu-reinstall" if args.reinstall_with_live_gpu_peer else
                   "private-services-gpu-active-removal" if args.remove_active_gpu_service else
                   "private-services-contention" if args.audio_contention else
                   "private-services-audio" if args.audio else
                   "private-services-gpu" if args.gpu else "private-services")
    out.mkdir(parents=True, exist_ok=True)
    for artifact in ("results.json", "timeout.json"):
        (out / artifact).unlink(missing_ok=True)
    c.OUT = out
    meta = json.loads(ui.manifest_path12().read_text(encoding="utf-8"))
    if args.source_commit and meta.get("source_commit") != args.source_commit:
        raise AssertionError("Installed baseline source commit differs from the requested commit")
    baseline = json.loads((stage / "compact/results.json").read_text(encoding="utf-8"))
    if not (baseline["passed"] and baseline["build_id"] == meta["build_id"]):
        raise AssertionError('Acceptance check failed: baseline["passed"] and baseline["build_id"] == meta["build_id"]')
    iso_name = ui.IMAGE12 + ".iso"
    if baseline["iso_sha256"] != meta["artifacts"][iso_name]["sha256"] or baseline["iso_sha256"] != ui.q.digest(ROOT / "dist" / iso_name):
        raise AssertionError("Installed baseline does not belong to the verified ISO")
    original = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{revision}-compact"
                / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, original, "m14-app-services-" + revision)
    product = "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"
    second = "/Applications/Windows/{A23B657D-838B-4C9B-8F9D-386E50C1A76B}"
    package = "npp.8.9.9.1.Installer.x64.msi"
    download = "/Users/Owner/Downloads/" + package
    damaged_dll = product + "/7z.dll"
    provenance = json.loads((ROOT / "third_party/7zip/provenance.json").read_bytes())
    expected_dll = provenance["original_payload_sha256"]["_7z.dll"]
    volume_lib = library(("remove",))
    colors = (0xff33966a, 0xffb54683) if revision == "stage13audit" else (0xffff0000, 0xff00ff00)
    if args.gpu:
        notify_dll, notify_app = notification_probe(out / "app-a", gpu_color=colors[0])
        _, second_probe = notification_probe(out / "app-b", gpu_color=colors[1])
    else:
        notify_dll, notify_app = notification_probe(out, audio_owner=args.audio_contention)
        second_probe = notification_probe(out / "second")[1] if args.audio_contention else notify_app
    audio = build_audio(out / "audio", standalone=True).read_bytes() if args.audio else None
    busy = (build_audio(out / "audio-busy", standalone=True, expect_busy=True).read_bytes()
            if args.audio_contention else None)

    def boot(name):
        extra = []
        if args.audio and name != "framework-pair-install":
            extra = ["-audiodev", f"wav,id=audio1413,path={work / (name + '.wav')},out.frequency=48000,out.channels=2,out.format=s16",
                     "-device", "ich9-intel-hda,id=hda1413",
                     "-device", "hda-duplex,bus=hda1413.0,audiodev=audio1413"]
        if args.gpu and name != "framework-pair-install":
            extra = ["-device", "virtio-gpu-gl-pci"]
        vm = ui.guest(work / name, disk, media="installed", ready="M7_DESKTOP_READY",
                      resolution=(1920, 1080), ram=512, extra=extra)
        if args.gpu and extra:
            vm.args[vm.args.index("-display")+1] = "egl-headless"
        ui.s.normal_boot(vm)
        return vm

    def desktop(guest):
        guest.wait("M7_DESKTOP_READY build=" + baseline["build_id"])
        pointer = ui.Pointer(guest)
        if args.gpu:
            pointer.drain = lambda: drain_edges(guest)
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
            if not any(control[5] == 54023 for control in f.controls(guest)):
                break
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
            status, message, console = output(guest)
            diagnostic = {
                "control": control,
                "timeout_seconds": timeout,
                "status": status,
                "message": message,
                "console": console,
                "serial_tail": guest.log()[start:][-12000:],
            }
            if args.gpu:
                diagnostic["gpu_owner_handle_pairs"] = gpu_contexts(guest)
            (out / "timeout.json").write_text(json.dumps(diagnostic, indent=2) + "\n", encoding="utf-8")
            raise TimeoutError(f"Windows Apps control {control} timed out: {out / 'timeout.json'}")
        pointer.drain()
        status, message, console = output(guest)
        if not (status[2] == expected_exit):
            raise AssertionError((status, message, console))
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
        if not (console.count("M1411_PRIVATE_SCM_DISPATCH_PASS") == 2):
            raise AssertionError(console)
        if not ("M1411_PRIVATE_SCM_REGISTRATION_PASS" in console):
            raise AssertionError(console)
        if not ("M1411_LOCAL_COM_BROKER_PASS" in console):
            raise AssertionError(console)
        return console

    def run_background_service(guest, pointer, root, verb):
        choose_product(guest, pointer, root)
        pointer.desktop(12301, True)
        select(guest, pointer, root + "/service-" + verb + ".exe")
        console = action(guest, pointer, 54011)
        marker = "M1411_BACKGROUND_SERVICE_STARTED" if verb == "start" else "M1411_BACKGROUND_SERVICE_STOPPED"
        if not (marker in console):
            raise AssertionError(console)
        return console

    def play(guest, pointer, root):
        choose_product(guest, pointer, root)
        pointer.desktop(12301, True)
        select(guest, pointer, root + "/audio-probe.exe")
        marker = len(guest.log())
        console = action(guest, pointer, 54011)
        if not ("M1413_AUDIO_CALLER_PASS" in console):
            raise AssertionError(console)
        log = guest.log()[marker:]
        if not (log.count("M74_AUDIO_HDA_PLAYING") == 1):
            raise AssertionError(log)
        if not (log.count("M74_AUDIO_FINISHED") == 1):
            raise AssertionError(log)

    def drain_edges(guest):
        deadline = time.monotonic() + 30
        while time.monotonic() < deadline:
            if (not ui.integer(guest, "mouse_dirty", True)
                    and ui.integer(guest, "mouse_head11", True) == ui.integer(guest, "mouse_tail11", True)
                    and ui.integer(guest, "head", True) == ui.integer(guest, "tail", True)):
                return
            time.sleep(.025)
        raise TimeoutError("Guest did not consume its queued input")

    def review_installer(guest, pointer):
        pointer.desktop(12013, True)
        if c.flag(guest, "picker12") != 9:
            raise AssertionError("Windows installer chooser did not open")
        pointer.desktop(54019, True)
        c.key(guest, "ctrl", "a")
        c.type_text(guest, "/Users/Owner/Downloads")
        c.key(guest, "ret")
        select(guest, pointer, download)
        pointer.desktop(54011, True)
        if "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" not in action(guest, pointer, 12000):
            raise AssertionError("The installer did not pass review")

    def reopen_windows_apps(guest, pointer):
        pointer.desktop(49002, True, settle=False)
        if not c.flag(guest, "launcher"):
            pointer.desktop(0, True, settle=False)
        if c.flag(guest, "start_manage11"):
            pointer.desktop(42008, True, settle=False)
        pointer.desktop(42004, True, settle=False)

        def send_key(*keys):
            guest.qmp("send-key", {"keys": [{"type": "qcode", "data": key} for key in keys], "hold-time": 40})
            time.sleep(.16)
            pointer.drain()

        send_key("ctrl", "a")
        for character in "windows apps":
            send_key("spc" if character == " " else character)
        rows = t.s.results(guest)
        matches = [index for index, row in enumerate(rows) if row == (1, 19)]
        if len(matches) != 1:
            raise AssertionError(rows)
        if len(rows) == 1:
            send_key("ret")
        else:
            pointer.desktop(42200 + matches[0], True, settle=False)

    def gpu_contexts(guest):
        address = ui.symbol("gpu1413_contexts", 32, True)[0]
        raw = ui.memory(guest, address, 32)
        return [(owner, handle) for owner, handle in struct.iter_unpack("<QQ", raw) if owner and handle]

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
        if not (product + "/product.bin" in f.entries(guest)):
            raise AssertionError('Acceptance check failed: product + "/product.bin" in f.entries(guest)')
        review_installer(guest, pointer)
        pointer.desktop(12001, True)
        action(guest, pointer, 12003, timeout=600)
        if not (second + "/product.bin" in f.entries(guest)):
            raise AssertionError('Acceptance check failed: second + "/product.bin" in f.entries(guest)')
    volume = StoppedDisk(disk, volume_lib)
    try:
        status = volume_lib.v6_remove(ctypes.byref(volume.volume), damaged_dll.encode())
        if status != 0:
            raise AssertionError(f"Could not remove {damaged_dll} from the owned fixture: {status}")
        for root in (product, second):
            for leaf in ("service-probe.exe", "service-client.exe", "service-reopen.exe",
                         "service-start.exe", "service-stop.exe", "com-server.exe"):
                volume.put(root + "/" + leaf, notify_app if root == product else second_probe)
            volume.put(root + "/ComFixture.dll", notify_dll)
        if audio:
            for root, (left, right) in ((product, (3000, 6000)), (second, (6000, -3000))):
                volume.put(root + "/audio-probe.exe", audio)
                volume.put(root + "/Audio1413.wav", audio_sample(left, right))
        if busy:
            volume.put(product + "/Arbitration1413.wav", audio_sample(1500, 1500, periods=24000))
            volume.put(second + "/audio-busy.exe", busy)
    finally:
        volume.close()
    if busy:
        with boot("private-services-contention") as guest:
            pointer = desktop(guest)
            run_service(guest, pointer, product, False)
            pointer.drain = lambda: drain_edges(guest)
            run_background_service(guest, pointer, product, "start")
            choose_product(guest, pointer, second)
            pointer.desktop(12301, True)
            select(guest, pointer, second + "/audio-busy.exe")
            marker = len(guest.log())
            console = action(guest, pointer, 54011)
            if not ("M1413_AUDIO_OTHER_APP_BUSY_PASS" in console):
                raise AssertionError(console)
            if not ("M74_AUDIO_HDA_PLAYING" not in guest.log()[marker:]):
                raise AssertionError('Acceptance check failed: "M74_AUDIO_HDA_PLAYING" not in guest.log()[marker:]')
            if not ("M74_AUDIO_FINISHED" not in guest.log()[marker:]):
                raise AssertionError('Acceptance check failed: "M74_AUDIO_FINISHED" not in guest.log()[marker:]')
            run_background_service(guest, pointer, product, "stop")
            play(guest, pointer, second)
        report = {
            "passed": True, "build_id": meta["build_id"], "iso_sha256": baseline["iso_sha256"],
            "app_ids": {"7-Zip": product.rsplit("/", 1)[1], "Notepad++": second.rsplit("/", 1)[1]},
            "foreign_stop_preserved_active_stream": True, "foreign_playback_error": 170,
            "second_app_played_after_owner_stop": True,
            "output": audio_result(work / "private-services-contention.wav", ("Notepad++",), contention=True),
        }
        (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        return
    with boot("private-services-run") as guest:
        pointer = desktop(guest)
        if damaged_dll in f.entries(guest):
            raise AssertionError(f"Repair fixture still contains {damaged_dll}")
        pair = {"app_a_dll_absent_before_repair": True,
                "app_a_service": run_service(guest, pointer, product, False),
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
            ]
            if args.gpu:
                concurrent = gpu_contexts(guest)
                if not (len(concurrent) == 2 and concurrent[0][0] != concurrent[1][0]):
                    raise AssertionError(concurrent)
            pair["simultaneous_services"].append(run_background_service(guest, pointer, product, "stop"))
            if args.gpu:
                if not (len(gpu_contexts(guest)) == 1):
                    raise AssertionError('Acceptance check failed: len(gpu_contexts(guest)) == 1')
                pair["simultaneous_services"].append(run_background_service(guest, pointer, second, "stop"))
                if not (not gpu_contexts(guest)):
                    raise AssertionError('Acceptance check failed: not gpu_contexts(guest)')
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
        if not (any(path.startswith(maintenance + "/") for path in entries)):
            raise AssertionError('Acceptance check failed: any(path.startswith(maintenance + "/") for path in entries)')
        if not (second + "/product.bin" in entries):
            raise AssertionError('Acceptance check failed: second + "/product.bin" in entries')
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
        actual_dll = ui.s.s.document(disk, damaged_dll, 8 * 1024**2)
        actual_digest = hashlib.sha256(actual_dll).hexdigest()
        if actual_digest != expected_dll:
            raise AssertionError(f"Repair restored unexpected bytes for {damaged_dll}: {actual_digest}")
        pair["app_a_repaired_dll_sha256"] = actual_digest
        pair["app_a_service_after_repair"] = run_service(guest, pointer, product, True)
        drain_idle = pointer.drain
        pointer.drain = lambda: drain_edges(guest)
        try:
            pair["app_b_background_after_repair"] = run_background_service(guest, pointer, second, "start")
            if args.gpu:
                before_removal = gpu_contexts(guest)
                if len(before_removal) != 1:
                    raise AssertionError(before_removal)
                if args.remove_active_gpu_service:
                    pair["app_a_background_before_removal"] = run_background_service(guest, pointer, product, "start")
                    both = gpu_contexts(guest)
                    if len(both) != 2 or before_removal[0] not in both:
                        raise AssertionError(both)
                    removed_context = next(context for context in both if context != before_removal[0])
                    generation_record = "/Data/Windows/InstallGenerations/" + product.rsplit("/", 1)[1]
                    original_generation, = struct.unpack("<Q", ui.s.s.document(disk, generation_record, 8))
                    if not original_generation:
                        raise AssertionError("App A has no persistent installation generation")
                    choose_product(guest, pointer, product)
                    pointer.desktop(12002, True)
                    marker = len(guest.log())
                    pointer.desktop(12003, True)
                    if "M8_CPL3_CREATED" in guest.log()[marker:]:
                        raise AssertionError("Removal started while app A's service was live")
                    if product + "/product.bin" not in f.entries(guest) or gpu_contexts(guest) != both:
                        raise AssertionError("A refused removal changed the installed app or GPU contexts")
                    pair["app_a_stop_before_removal"] = run_background_service(guest, pointer, product, "stop")
                    if gpu_contexts(guest) != before_removal:
                        raise AssertionError("Stopping app A did not release its GPU context independently")
            choose_product(guest, pointer, product)
            pointer.desktop(12002, True)
            action(guest, pointer, 12003, timeout=600)
            if not (not any(path == product or path.startswith(product + "/") for path in f.entries(guest))):
                raise AssertionError('Acceptance check failed: not any(path == product or path.startswith(product + "/") for path in f.entries(guest))')
            if args.gpu:
                after_removal = gpu_contexts(guest)
                if after_removal != before_removal:
                    raise AssertionError(f"GPU owners before/after removal: retained={before_removal}, observed={after_removal}")
            if args.reinstall_with_live_gpu_peer:
                removed_generation, = struct.unpack("<Q", ui.s.s.document(disk, generation_record, 8))
                if removed_generation != original_generation:
                    raise AssertionError((original_generation, removed_generation))
                reopen_windows_apps(guest, pointer)
                pointer.desktop(12001, True, settle=False)
                action(guest, pointer, 12003, timeout=600)
                if product + "/product.bin" not in f.entries(guest):
                    raise AssertionError("App A did not reinstall")
                reinstalled_generation, = struct.unpack("<Q", ui.s.s.document(disk, generation_record, 8))
                if reinstalled_generation != original_generation + 1 or gpu_contexts(guest) != before_removal:
                    raise AssertionError((original_generation, reinstalled_generation, gpu_contexts(guest)))
                reinstalled_dll = ui.s.s.document(disk, damaged_dll, 8 * 1024**2)
                if hashlib.sha256(reinstalled_dll).hexdigest() != expected_dll:
                    raise AssertionError("App A reinstallation produced an unexpected DLL")
                pair["app_a_installation_generations"] = [original_generation, removed_generation, reinstalled_generation]
            pair["app_b_service_still_running_after_removal"] = run_background_service(
                guest, pointer, second, "stop")
            if args.gpu and gpu_contexts(guest):
                raise AssertionError("A GPU context survived the second app's explicit stop")
        finally:
            pointer.drain = drain_idle
        if audio:
            play(guest, pointer, second)
    with boot("private-services-reboot") as guest:
        pointer = desktop(guest)
        pair["app_b_service_after_reboot"] = run_service(guest, pointer, second, True)
        if args.gpu:
            if not (not gpu_contexts(guest)):
                raise AssertionError('Acceptance check failed: not gpu_contexts(guest)')
            address, size = ui.symbol("gpu1413_windows", installed=True)
            if not (ui.memory(guest, address, size) == bytes(size)):
                raise AssertionError('Acceptance check failed: ui.memory(guest, address, size) == bytes(size)')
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
    if args.gpu:
        report["virgl"] = {
            "app_ids": {"7-Zip": product.rsplit("/", 1)[1], "Notepad++": second.rsplit("/", 1)[1]},
            "expected_bgra": {"7-Zip": f"{colors[0]:#010x}", "Notepad++": f"{colors[1]:#010x}"},
            "notepad_fixture_sha256": hashlib.sha256(second_probe).hexdigest(),
            "simultaneous_process_contexts": len(concurrent),
            "concurrent_owner_handle_pairs": concurrent,
            "second_owner_handle_pair_before_first_removal": before_removal[0],
            "second_owner_handle_pair_after_first_removal": after_removal[0],
            "second_context_survived_first_removal": True,
            "second_service_verified_pixels_before_stop_and_after_reboot": True,
            "gpu_contexts_retained": 0,
        }
    if args.remove_active_gpu_service:
        report["virgl"]["app_a_owner_handle_pair_before_stop"] = removed_context
        report["virgl"]["active_app_a_removal_refused"] = True
    if args.reinstall_with_live_gpu_peer:
        report["virgl"]["second_context_survived_first_reinstall"] = True
    (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
