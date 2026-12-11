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
parser.add_argument("--revision", choices=("stage13iso", "stage13fmt"), default="stage13iso")
parser.add_argument("--probe", choices=("activation-context", "format-message"), default="activation-context")
args = parser.parse_args()
revision = args.revision
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7", "EngacerOS-M14" + revision.upper()),
                             ("m14stage7", "m14" + revision)))
sys.meta_path.insert(0, replay7.ReplayLoader())
from window144_native import ROOT, StoppedDisk, c, clone, library, t, task, ui
from m1 import command, pinned_tools


def build(work):
    tools = pinned_tools()
    exports = ("GetModuleHandleW", "GetStdHandle", "GetLastError", "SetLastError",
               "QueryActCtxW", "WriteFile", "ExitProcess")
    if args.probe == "format-message":
        exports += ("FormatMessageA", "FormatMessageW")
    definition = work / "kernel32.def"
    definition.write_text("LIBRARY kernel32.dll\nEXPORTS\n" + "\n".join(exports) + "\n")
    imports = work / "kernel32.lib"
    command([tools["lld-link"], "/lib", "/machine:x64", "/def:" + str(definition), "/out:" + str(imports)])
    obj = work / "probe.obj"
    command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2", "-Wall", "-Wextra", "-Werror",
             "-ffreestanding", "-fno-builtin", "-fno-stack-protector", "-mno-stack-arg-probe",
             *(["-DFORMAT_MESSAGE_AUDIT"] if args.probe == "format-message" else []),
             "-c", ROOT / "tests/m14/actctx_query_audit.c", "-o", obj])
    exe = work / "probe.exe"
    command([tools["lld-link"], "/nodefaultlib", "/timestamp:0", "/subsystem:console", "/manifest:no",
             "/entry:entry", "/dynamicbase", "/fixed:no", "/out:" + str(exe), obj, imports])
    return exe


def rows(output):
    prefix = "FORMAT" if args.probe == "format-message" else "ACTCTX"
    return [tuple(map(int, row.split())) for row in re.findall(rf"^{prefix}_AUDIT ([0-9 ]+)$", output, re.M)]


def main():
    stage = ROOT / "build/m14-native" / revision
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    manifest = json.loads(ui.manifest_path12().read_bytes())
    if not baseline["passed"] or baseline["build_id"] != manifest["build_id"]:
        raise RuntimeError("The installed baseline belongs to another build")
    original = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{revision}-compact"
                / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, original, "activation-context-reference")
    exe = build(work)
    host_output = subprocess.check_output([exe], text=True, timeout=15)
    host = rows(host_output)
    if args.probe == "format-message":
        summary = [row for row in host if row[1] == 0xffffffff]
        if len(host) != 32 or [row[2:4] for row in summary] != [(128, 128)] * 2:
            raise AssertionError(host)
        columns = ["wide", "code", "length", "last_error", "text_hash", "untouched"]
    else:
        if [row[:2] for row in host] != [(2, 64), (6, 0), (6, 1), (6, 64), (6, 256)]:
            raise AssertionError(host)
        columns = ["info", "capacity", "success", "last_error", "used", "changed_bytes"]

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
    passed = native == host
    report = dict(passed=passed, build_id=manifest["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=hashlib.sha256(exe.read_bytes()).hexdigest(),
                  columns=columns,
                  windows=host, native=native, output=output)
    result = json.dumps(report, indent=2)
    (stage / (args.probe + "-audit.json")).write_text(result + "\n", encoding="utf-8")
    print(result)
    if not passed:
        raise AssertionError(native)


if __name__ == "__main__":
    main()
