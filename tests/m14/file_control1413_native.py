"""Verify DeviceIoControl through a protected Windows x64 process in QEMU."""
import hashlib
import json
import os
from pathlib import Path
import sys

import replay7

revision = "stage13fsctl"
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7", "EngacerOS-M14" + revision.upper()),
                             ("m14stage7", "m14" + revision)))
sys.meta_path.insert(0, replay7.ReplayLoader())
from window144_native import ROOT, StoppedDisk, c, clone, library, t, task, ui

sys.path.insert(0, str(ROOT / "tools/build"))
from m1 import command, pinned_tools


def build(out):
    tools = pinned_tools()
    definition, library_path = out / "kernel32.def", out / "kernel32.lib"
    obj, exe = out / "file-control.obj", out / "file-control.exe"
    exports = ("CreateFileW", "DeviceIoControl", "WriteFile", "CloseHandle",
               "GetLastError", "GetStdHandle", "ExitProcess")
    definition.write_text("LIBRARY kernel32.dll\nEXPORTS\n" + "\n".join(exports) + "\n", encoding="ascii")
    command([tools["lld-link"], "/lib", "/machine:x64", "/def:" + str(definition), "/out:" + str(library_path)])
    command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2", "-Wall", "-Wextra",
             "-Werror", "-ffreestanding", "-fno-builtin", "-fno-stack-protector", "-c",
             ROOT / "tests/m14/file_control1413_probe.c", "-o", obj])
    command([tools["lld-link"], "/nodefaultlib", "/timestamp:0", "/subsystem:console", "/entry:entry",
             "/dynamicbase", "/fixed:no", "/out:" + str(exe), obj, library_path])
    return exe.read_bytes()


def main():
    stage = ROOT / "build/m14-native" / revision
    out = stage / "file-control"
    out.mkdir(parents=True, exist_ok=True)
    c.OUT = out
    fixture = build(out)
    manifest = json.loads(ui.manifest_path12().read_bytes())
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == manifest["build_id"]
    source = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{revision}-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, source, "m1413-file-control")

    def boot(name):
        guest = ui.guest(work / name, disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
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
    volume = StoppedDisk(disk, library())
    try:
        volume.put("/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}/7zFM.exe", fixture)
    finally:
        volume.close()
    with boot("file-control") as guest:
        pointer = desktop(guest)
        task(guest, pointer, 12005)
        marker = len(guest.log())
        try:
            output = task(guest, pointer, 12100)
        finally:
            (out / "serial.log").write_text(guest.log()[marker:], encoding="utf-8")
        assert "M1413_FILE_CONTROL_PASS" in output, output
    report = dict(passed=True, build_id=manifest["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=hashlib.sha256(fixture).hexdigest(),
                  expected_range=[75, 25], eof_empty=True, rejected_write_only=True,
                  rejected_short_buffer=True, rejected_overflow=True, rejected_closed_handle=True)
    (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
