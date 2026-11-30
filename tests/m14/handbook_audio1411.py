"""Capture native M14.11 audio playback and invalid-file states."""
import hashlib
import json
import os
from pathlib import Path
import io
import wave

from handbook_apps1411 import ROOT, c, clone, t, ui
from inspect_native2 import StoppedDisk, library


def main():
    stage = ROOT / "build/m14-native/stage11"
    target = stage / "handbook-audio-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-audio")
    sample = io.BytesIO()
    with wave.open(sample, "wb") as stream:
        stream.setparams((1, 2, 48000, 0, "NONE", "not compressed"))
        tone = b"".join(int(1800 if i % 120 < 60 else -1800).to_bytes(2, "little", signed=True)
                        for i in range(120))
        stream.writeframes(tone * 8000)
    volume = StoppedDisk(disk, library())
    try:
        volume.put("/Users/Owner/Music/Handbook.wav", sample.getvalue())
        volume.put("/Users/Owner/Music/Invalid.wav", b"Invalid WAV sample")
    finally:
        volume.close()
    extra = ["-audiodev", f"wav,id=audio74,path={work / 'audio-output.wav'},out.frequency=48000,out.channels=2,out.format=s16",
             "-device", "ich9-intel-hda,id=hda74", "-device", "hda-duplex,bus=hda74.0,audiodev=audio74"]
    captures = {}
    report = dict(build_id=baseline["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=proof["source_sha256"], captures=captures)
    with ui.guest(work / "desktop", disk, media="installed", ready="M7_DESKTOP_READY",
                  resolution=(1920, 1080), ram=512, extra=extra) as guest:
        ui.s.normal_boot(guest)
        assert "M7_DESKTOP_READY build=" + baseline["build_id"] in guest.log()
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)

        def capture(name, action=None):
            if action is not None:
                pointer.desktop(action, True)
            pointer.drain()
            guest.qmp("stop")
            try:
                ui.raw_shot(guest, target, name, True)
            finally:
                guest.qmp("cont")
            path = target / (name + ".png")
            captures[name] = dict(screenshot=path.name, sha256=hashlib.sha256(path.read_bytes()).hexdigest())
            (target / "results.json").write_bytes((json.dumps(report, indent=2) + "\n").encode())
            print(f"Captured {name}", flush=True)

        def select(name, screenshot):
            t.close_all(guest, pointer)
            t.launch(guest, pointer, "files", 1)
            pointer.desktop(40015, True)
            c.key(guest, "ctrl", "a")
            c.type_text(guest, "/Users/Owner/Music")
            c.key(guest, "ret")
            pointer.desktop(t.f.item(guest, pointer, name), True)
            if screenshot:
                capture(screenshot)
            c.key(guest, "ret")

        t.launch(guest, pointer, "media player", 16)
        capture("audio-start-window")
        select("Invalid.wav", None)
        capture("audio-invalid-wav")
        select("Handbook.wav", "audio-file-selected")
        capture("audio-ready")
        assert t.f.app(guest)["path"].endswith("/Handbook.wav")
        at = len(guest.log())
        pointer.desktop(18001, True, settle=False)
        guest.wait("M74_AUDIO_HDA_PLAYING", at, 10)
        capture("audio-playing")
        capture("audio-paused", 18001)
        capture("audio-resumed", 18001)
        capture("audio-muted", 18005)
        pointer.desktop(18005, True)
        capture("audio-stopped", 18002)


if __name__ == "__main__":
    main()
