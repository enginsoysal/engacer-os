"""Run an owned manifest-free Win64 activation-context request on Windows and Engacer."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys

import replay7

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--revision", choices=("stage13iso", "stage13act"), default="stage13act")
revision = parser.parse_args().revision
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7", "EngacerOS-M14" + revision.upper()),
                             ("m14stage7", "m14" + revision)))
sys.meta_path.insert(0, replay7.ReplayLoader())
from window144_native import ROOT, StoppedDisk, c, clone, library, t, task, ui
from m1 import command, pinned_tools


def build(work):
    tools = pinned_tools()
    exports = ("GetModuleHandleW", "GetStdHandle", "GetLastError", "SetLastError",
               "QueryActCtxW", "WriteFile", "ExitProcess")
    definition = work / "kernel32.def"
    definition.write_text("LIBRARY kernel32.dll\nEXPORTS\n" + "\n".join(exports) + "\n")
    imports = work / "kernel32.lib"
    command([tools["lld-link"], "/lib", "/machine:x64", "/def:" + str(definition), "/out:" + str(imports)])
    obj = work / "probe.obj"
    command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2", "-Wall", "-Wextra", "-Werror",
             "-ffreestanding", "-fno-builtin", "-fno-stack-protector", "-mno-stack-arg-probe",
             "-c", ROOT / "tests/m14/actctx_query_audit.c", "-o", obj])
    exe = work / "probe.exe"
    command([tools["lld-link"], "/nodefaultlib", "/timestamp:0", "/subsystem:console", "/manifest:no",
             "/entry:entry", "/dynamicbase", "/fixed:no", "/out:" + str(exe), obj, imports])
    return exe


def rows(output):
    return [tuple(map(int, row.split())) for row in re.findall(r"^ACTCTX_AUDIT ([0-9 ]+)$", output, re.M)]


def main():
    stage = ROOT / "build/m14-native" / revision
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    manifest = json.loads(ui.manifest_path12().read_bytes())
    if not baseline["passed"] or baseline["build_id"] != manifest["build_id"]:
        raise RuntimeError("The installed baseline belongs to another build")
    original = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{revision}-compact"
                / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, original, "activation-context-false-success")
    exe = build(work)
    host_output = subprocess.check_output([exe], text=True, timeout=15)
    host = rows(host_output)
    if len(host) != 5 or any(row[2:4] != (0, 122) or row[4] <= row[1] or row[5] != 0
                             for row in host[1:4]):
        raise AssertionError(host)

    def launch(label):
        guest = ui.guest(work / label, disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(guest)
        return guest

    def windows_apps(guest):
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "windows apps", 19)
        return pointer

    with launch("install-console-slot") as guest:
        pointer = windows_apps(guest)
        pointer.desktop(12001, True)
        task(guest, pointer, 12003)

    volume = StoppedDisk(disk, library())
    try:
        # Keep the qualified console entry point and change only this disposable app image.
        product = "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}/7z.exe"
        volume.put(product, exe.read_bytes())
    finally:
        volume.close()

    with launch("query-from-native-process") as guest:
        output = task(guest, windows_apps(guest), 12005)
    native = rows(output.replace("\r", ""))
    expected = [(6, capacity, 0, 50, 0, 0) for capacity in (0, 1, 64, 256)]
    passed = len(native) == 5 and native[0][0:3] == (2, 64, 1) and native[1:] == expected
    report = dict(passed=passed, build_id=manifest["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=hashlib.sha256(exe.read_bytes()).hexdigest(),
                  columns=["info", "capacity", "success", "last_error", "used", "changed_bytes"],
                  windows=host, native=native, output=output)
    result = json.dumps(report, indent=2)
    (stage / "activation-context-audit.json").write_text(result + "\n", encoding="utf-8")
    print(result)
    if not passed:
        raise AssertionError(native)


if __name__ == "__main__":
    main()
