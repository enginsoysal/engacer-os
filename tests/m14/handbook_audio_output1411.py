"""Capture native M14.11 stereo WAV and the unavailable output state."""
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
    target = stage / "handbook-audio-output-captures"
    target.mkdir(exist_ok=True)
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    accepted = json.loads((ROOT / "evidence/M14/11/acceptance-results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == accepted["build_id"]
    assert baseline["iso_sha256"] == accepted["iso_sha256"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, proof = clone(ui, source, "m1411-handbook-audio-output")
    sample = io.BytesIO()
    with wave.open(sample, "wb") as stream:
        stream.setparams((2, 2, 44100, 0, "NONE", "not compressed"))
        tone = b"".join(int(1800 if i % 120 < 60 else -1800).to_bytes(2, "little", signed=True)
                        for i in range(120))
        stream.writeframes(tone * 8000)
    volume = StoppedDisk(disk, library())
    try:
        volume.put("/Users/Owner/Music/Stereo.wav", sample.getvalue())
    finally:
        volume.close()
    captures = {}
    report = dict(build_id=baseline["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=proof["source_sha256"], captures=captures)
    with ui.guest(work / "desktop", disk, media="installed", ready="M7_DESKTOP_READY",
                  resolution=(1920, 1080), ram=512) as guest:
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


        select("Stereo.wav", None)
        capture("audio-stereo-44100")
        capture("audio-no-output", 18001)
        capture("audio-quieter", 18003)
        capture("audio-louder", 18004)
        capture("audio-quiet-muted", 18005)
        capture("audio-unmuted", 18005)


if __name__ == "__main__":
    main()
