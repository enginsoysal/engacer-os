"""Verify CLR detection and classified refusal in an installed M14.11 guest."""
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import replay7

replay7.REPLACEMENTS.append(("EngacerOS-M14STAGE2", "EngacerOS-M14STAGE11"))
sys.meta_path.insert(0, replay7.ReplayLoader())
from inspect_native2 import ROOT, StoppedDisk, c, check, clone, library, output, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    out = stage / "clr-fixture"
    out.mkdir(parents=True, exist_ok=True)
    fixture = out / "Managed.exe"
    source = fixture.with_suffix(".cs")
    source.write_text("public static class Program { public static int Main() { return 37; } }\n",
                      encoding="ascii")
    compiler = Path(os.environ["WINDIR"]) / "Microsoft.NET/Framework64/v4.0.30319/csc.exe"
    subprocess.run([str(compiler), "/nologo", "/platform:x64", f"/out:{fixture}", str(source)],
                   check=True)
    assert subprocess.run([str(fixture)]).returncode == 37

    meta = json.loads(ui.manifest_path12().read_text(encoding="utf-8"))
    baseline = json.loads((stage / "compact/results.json").read_text(encoding="utf-8"))
    assert baseline["passed"] and baseline["build_id"] == meta["build_id"]
    original = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
                / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, original, "m1411-managed")
    product = "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"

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

    with boot("install-control") as guest:
        pointer = desktop(guest)
        start = len(guest.log())
        pointer.desktop(12001, True)
        pointer.desktop(12003, True, settle=False)
        guest.wait("M8_JOB_DONE", start, 180)

    data = fixture.read_bytes()
    invalid = bytearray(data)
    pe = struct.unpack_from("<I", data, 60)[0]
    struct.pack_into("<I", invalid, pe + 24 + 228, 1)
    volume = StoppedDisk(disk, library())
    try:
        volume.put("/Users/Owner/Downloads/Managed.exe", data)
        volume.put("/Users/Owner/Downloads/Invalid-clr.exe", bytes(invalid))
        volume.put(product + "/7z.exe", data)
    finally:
        volume.close()

    with boot("check-managed") as guest:
        pointer = desktop(guest)
        state, message, inspection = check(guest, pointer, "/Users/Owner/Downloads/Managed.exe")
        assert state[0] == 2 and state[2] == 0, (state, message, inspection)
        assert "CLR header present" in inspection and "No app code was executed." in inspection
        start = len(guest.log())
        pointer.desktop(12005, True, settle=False)
        guest.wait("M8_JOB_FAILED", start, 180)
        pointer.drain()
        state, message, execution = output(guest)
        assert state[0] == 3 and state[2] == 1, (state, message, execution)
        assert "requires CLR activation" in message + execution, (message, execution)
        invalid_state, invalid_message, invalid_text = check(
            guest, pointer, "/Users/Owner/Downloads/Invalid-clr.exe")
        assert invalid_state[0] == 3 and invalid_state[2] == 1, (invalid_state, invalid_text)
        assert "CLR directory is invalid" in invalid_message + invalid_text
        (out / "serial.log").write_text(guest.log(), encoding="utf-8")

    report = {"passed": True, "source_commit": meta["source_commit"], "build_id": meta["build_id"],
              "iso_sha256": meta["artifacts"]["EngacerOS-M14STAGE11.iso"]["sha256"],
              "observer_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
              "fixture_sha256": hashlib.sha256(data).hexdigest(), "windows_exit_status": 37,
              "inspection": inspection,
              "execution_status": state[2], "execution_message": message, "execution_output": execution,
              "malformed_directory_message": invalid_message}
    result = json.dumps(report, indent=2) + "\n"
    (out / "results.json").write_text(result, encoding="utf-8")
    print(result, end="")


if __name__ == "__main__":
    main()
