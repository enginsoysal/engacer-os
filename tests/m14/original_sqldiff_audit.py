"""Run an unmodified SQLite vendor binary via the installed app executable picker."""
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import time
import zipfile

import replay7

revision = "stage13fmt"
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7", "EngacerOS-M14" + revision.upper()),
                             ("m14stage7", "m14" + revision)))
sys.meta_path.insert(0, replay7.ReplayLoader())
from window144_native import ROOT, StoppedDisk, c, clone, f, library, t, task, ui
from pe_fingerprint import fingerprint


def main():
    vendor = Path(os.environ["LOCALAPPDATA"]) / "EngacerOS/Audits/sqlite-3540100"
    zip_path = vendor / "sqlite-tools-win-x64-3540100.zip"
    pin = "e171f3993a992edf076746926dd52b5e2ebfabaee38818e74987e1d8112ab987"
    if hashlib.sha3_256(zip_path.read_bytes()).hexdigest() != pin:
        raise RuntimeError("The vendor archive fails its published hash")
    with zipfile.ZipFile(zip_path) as archive:
        original = archive.read("sqldiff.exe")
    executable = vendor / "sqldiff.exe"
    if executable.read_bytes() != original:
        raise RuntimeError("The Windows comparison file differs from the vendor executable")
    windows = subprocess.run([executable], cwd=vendor, capture_output=True, text=True, timeout=15)
    expected = "two database arguments required"
    if windows.returncode != 1 or expected not in windows.stderr + windows.stdout:
        raise AssertionError((windows.returncode, windows.stdout, windows.stderr))

    stage = ROOT / "build/m14-native" / revision
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    manifest = json.loads(ui.manifest_path12().read_bytes())
    if not baseline["passed"] or baseline["build_id"] != manifest["build_id"]:
        raise RuntimeError("The installed baseline belongs to another build")
    source = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{revision}-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, source, "original-sqldiff-audit")
    product = "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"
    path = product + "/sqldiff.exe"

    def boot(label):
        guest = ui.guest(work / label, disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(guest)
        return guest

    def desktop(guest):
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "windows apps", 19)
        return pointer

    with boot("prepare-installed-shell") as guest:
        pointer = desktop(guest)
        pointer.desktop(12001, True)
        task(guest, pointer, 12003)

    volume = StoppedDisk(disk, library())
    try:
        volume.put(path, original)
    finally:
        volume.close()
    if ui.s.s.document(disk, path, 8 * 1024 * 1024) != original:
        raise AssertionError("Native volume bytes differ from the vendor executable")

    booted = boot("original-x64-binary")
    with booted as guest:
        pointer = desktop(guest)
        pointer.desktop(12208, True)
        pointer.desktop(12200, True)
        pointer.desktop(12301, True)
        index = f.entries(guest)[path]["index"]
        for _ in range(128):
            if any(row[5] == 55000 + index for row in f.controls(guest)):
                break
            pointer.desktop(54023, True)
        else:
            raise AssertionError("The original vendor binary was missing from the picker")
        pointer.desktop(55000 + index, True)
        marker = len(guest.log())
        pointer.desktop(54011, True, settle=False)
        deadline = time.monotonic() + 120
        while time.monotonic() < deadline:
            log = guest.log()[marker:]
            if "M8_JOB_DONE" in log or "M8_JOB_FAILED" in log:
                break
            time.sleep(0.1)
        else:
            raise TimeoutError("The native original binary attempt did not finish")
        pointer.drain()
        raw = ui.memory(guest, ui.symbol("info8", installed=True)[0], 496 + 16384)
        state, _, exit_code = struct.unpack_from("<III", raw)
        output = raw[496:].split(b"\0", 1)[0].decode(errors="replace")
        message = raw[304:496].split(b"\0", 1)[0].decode(errors="replace")
    pe_header = struct.unpack_from("<I", original, 60)[0]
    mapped_size = struct.unpack_from("<I", original, pe_header + 24 + 56)[0]
    observed_original = (f"Mapped original image: sqldiff.exe bytes={mapped_size} "
                         f"source-fnv32={fingerprint(original)}") in output
    if not observed_original or "M8_CPL3_CREATED" not in log:
        raise AssertionError((state, message, output, log))
    result = dict(build_id=manifest["build_id"], iso_sha256=baseline["iso_sha256"],
                  archive_sha3_256=pin, original_sha256=hashlib.sha256(original).hexdigest(),
                  scope="Ordinary product picker, original x64 sqldiff with no arguments",
                  original_file_bytes=len(original), pe_mapped_bytes=mapped_size,
                  windows_exit=windows.returncode, windows_output=(windows.stdout + windows.stderr).replace(str(executable), "sqldiff.exe"),
                  native_state=state, native_exit=exit_code, native_message=message,
                  native_output=output, trace=log.splitlines(),
                  matched_missing_arguments=exit_code == windows.returncode and expected in output)
    data = json.dumps(result, indent=2)
    (stage / "original-sqldiff-audit.json").write_text(data + "\n", encoding="utf-8")
    print(data)


if __name__ == "__main__":
    main()
