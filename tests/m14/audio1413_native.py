"""Exercise Windows PCM playback on the actual QEMU HDA controller."""
import argparse
import hashlib
import io
import json
import os
from pathlib import Path
import struct
import sys
import wave

import replay7
from audio1413_build import build

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--without-controller", action="store_true")
parser.add_argument("--image-revision", default="stage13", choices=("stage13", "stage13watch", "stage13status"))
args = parser.parse_args()
revision = args.image_revision
if args.without_controller and revision != "stage13status":
    parser.error("--without-controller requires the Stage 13 image with device error codes")
replay7.REPLACEMENTS.extend((
    ("EngacerOS-M14STAGE7", "EngacerOS-M14" + revision.upper()),
    ("m14stage7", "m14" + revision),
))
sys.meta_path.insert(0, replay7.ReplayLoader())
from window144_native import ROOT, StoppedDisk, c, clone, library, t, task, ui


def main():
    stage = ROOT / "build/m14-native" / revision
    out = stage / ("audio-no-controller" if args.without_controller else "audio")
    out.mkdir(parents=True, exist_ok=True)
    c.OUT = out
    fixture = build(out / "fixture", check_status=revision == "stage13status",
                    without_controller=args.without_controller)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    manifest = json.loads(ui.manifest_path12().read_bytes())
    assert baseline["passed"] and baseline["build_id"] == manifest["build_id"]
    source = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{revision}-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, source, "m1413-audio")
    capture = work / "hda.wav"
    extra = [
        "-audiodev", f"wav,id=audio1413,path={capture},out.frequency=48000,out.channels=2,out.format=s16",
        "-device", "ich9-intel-hda,id=hda1413",
        "-device", "hda-duplex,bus=hda1413.0,audiodev=audio1413",
    ]

    def boot(name):
        guest = ui.guest(work / name, disk, media="installed", ready="M7_DESKTOP_READY",
                         ram=128, extra=extra if name == "playback" and not args.without_controller else [])
        ui.s.normal_boot(guest)
        return guest

    def desktop(guest):
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "windows apps", 19)
        return pointer

    with boot("install-product") as guest:
        pointer = desktop(guest)
        pointer.desktop(12001, True)
        task(guest, pointer, 12003)

    sample = io.BytesIO()
    with wave.open(sample, "wb") as stream:
        stream.setparams((2, 2, 48000, 0, "NONE", "not compressed"))
        period = b"".join(struct.pack("<hh", sign * 3000, sign * 6000)
                          for sign in ([1] * 24 + [-1] * 24))
        stream.writeframes(period * 600)
    product = "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"
    volume = StoppedDisk(disk, library())
    try:
        volume.put(product + "/7zFM.exe", fixture.read_bytes())
        volume.put(product + "/AudioChild1413.exe", fixture.read_bytes())
        volume.put(product + "/Audio1413.wav", sample.getvalue())
    finally:
        volume.close()

    with boot("playback") as guest:
        pointer = desktop(guest)
        marker = len(guest.log())
        expected = "M1413_AUDIO_NO_CONTROLLER_PASS" if args.without_controller else "M1413_AUDIO_CALLER_PASS"
        assert expected in task(guest, pointer, 12100)
        log = guest.log()[marker:]
        assert log.count("M74_AUDIO_HDA_PLAYING") == (0 if args.without_controller else 2), log
        assert log.count("M74_AUDIO_FINISHED") == (0 if args.without_controller else 1), log
        assert ui.memory(guest, ui.symbol("owner74", 8, True)[0], 8) == bytes(8)
        state = ui.memory(guest, ui.symbol("info74", installed=True)[0], 64)
        assert struct.unpack_from("<Q", state, 40)[0] == 0
        (out / "serial.log").write_text(log, encoding="utf-8")

    if args.without_controller:
        assert log.count("M74_AUDIO_START_FAILED stage=0x0000000000000001") == 2, log
        report = dict(passed=True, build_id=manifest["build_id"], iso_sha256=baseline["iso_sha256"],
                      controller_present=False, device_error=1117, playback_attempts=2,
                      fixture_sha256=hashlib.sha256(fixture.read_bytes()).hexdigest(),
                      dma_bytes_after_process_exit=0)
        (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(report, indent=2))
        return

    raw = capture.read_bytes()
    assert raw[:4] == b"RIFF" and raw[8:16] == b"WAVEfmt " and raw[36:40] == b"data"
    assert struct.unpack_from("<IHHIIHH", raw, 16) == (16, 1, 2, 48000, 192000, 4, 16)
    # The Windows QEMU WAV backend can leave both size fields unset.
    assert struct.unpack_from("<I", raw, 4)[0] in (0, len(raw) - 8)
    assert struct.unpack_from("<I", raw, 40)[0] in (0, len(raw) - 44)
    stereo = struct.iter_unpack("<hh", raw[44:])
    matches = sum(abs(left) > 500 and abs(right - 2 * left) <= 8 for left, right in stereo)
    assert matches >= 12000, matches
    report = dict(passed=True, build_id=manifest["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=hashlib.sha256(fixture.read_bytes()).hexdigest(),
                  output_sha256=hashlib.sha256(raw).hexdigest(),
                  valid_stereo_frames=matches, dma_bytes_after_process_exit=0)
    (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
