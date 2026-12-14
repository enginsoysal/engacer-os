import argparse
import ctypes as c
import json
import os
from pathlib import Path

os.environ["ENGACER12_IMAGE"] = "EngacerOS-M14R2612145"
from native_stream2612145 import BLOCK, ORIGINAL, TARGET, StoppedDisk, library, ui

parser = argparse.ArgumentParser()
parser.add_argument("disk", type=Path)
parser.add_argument("output", type=Path)
args = parser.parse_args()
manifest = json.loads(ui.manifest_path12().read_text())
assert manifest["build_revision"] == "r2612145"
disk = args.disk.resolve()
base = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m2612-14-5-native-stream").resolve()
if not (disk.is_relative_to(base) and disk.name == "owned.img" and disk.is_file()
        and disk.stat().st_size == 20 * 1024**3):
    parser.error("Pass the owned sparse disk from the 2612.14.5 storage harness")
install_log = (disk.parent / "install/serial.log").read_text(encoding="utf-8")
assert "M6_INSTALL_PASS" in install_log
assert "M7_DESKTOP_READY build=" + manifest["build_id"] in install_log
args.output.mkdir(parents=True, exist_ok=True)
boot = ui.guest(disk.parent / "release-cold", disk, media="installed",
                ready="M7_DESKTOP_READY", ram=128, resolution=(1280, 800))
ui.s.normal_boot(boot)
with boot as guest:
    assert "M7_DESKTOP_READY build=" + manifest["build_id"] in guest.log()
    (args.output / "cold-boot.log").write_text(guest.log(), encoding="utf-8")

volume = StoppedDisk(disk, library())
try:
    ptr = c.byref(volume.volume)
    original_path = ORIGINAL.encode()
    assert volume.lib.v6_verify(ptr, original_path) == 0
    assert any(e.kind == 1 and e.path == TARGET and e.size == 15_000_000_000
               for e in volume.volume.entries)
    entry = next(e for e in volume.volume.entries if e.kind == 1 and e.path == original_path)
    position = volume.offset + entry.first * BLOCK
    volume.file.seek(position)
    original = volume.file.read(1)
    assert len(original) == 1
    try:
        volume.file.seek(position)
        volume.file.write(bytes([original[0] ^ 1]))
        volume.file.flush()
        rejected = volume.lib.v6_verify(ptr, original_path)
        assert rejected != 0
    finally:
        volume.file.seek(position)
        volume.file.write(original)
        volume.file.flush()
    assert volume.lib.v6_verify(ptr, original_path) == 0
finally:
    volume.close()

result = dict(build_id=manifest["build_id"], source_commit=manifest["source_commit"],
              disk_only_cold_boot_passed=True, file_corruption_rejected_status=rejected,
              restored_file_verifies=True)
(args.output / "cold-boot-and-corruption.json").write_text(json.dumps(result, indent=2) + "\n",
                                                           encoding="utf-8")
print(json.dumps(result), flush=True)
