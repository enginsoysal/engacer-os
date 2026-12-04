"""Run native Winspool staging and rejection checks on an owned QEMU guest."""
import hashlib
import json
import os
from pathlib import Path
import sys

import replay7

REVISION = "stage13spool"
replay7.REPLACEMENTS.extend((
    ("EngacerOS-M14STAGE7", "EngacerOS-M14" + REVISION.upper()),
    ("m14stage7", "m14" + REVISION),
))
sys.meta_path.insert(0, replay7.ReplayLoader())
from window144_native import ROOT, StoppedDisk, c, clone, f, library, t, task, ui
sys.path.insert(0, str(ROOT / "tools/build"))
from m1 import command, pinned_tools


def build(out):
    tools = pinned_tools()
    libraries = []
    exports = {
        "winspool.drv": ("OpenPrinterW", "StartDocPrinterW", "WritePrinter", "EndDocPrinter",
                         "AbortPrinter", "ClosePrinter"),
        "kernel32.dll": ("GetLastError", "GetStdHandle", "WriteFile", "ExitProcess"),
    }
    for dll, names in exports.items():
        definition = out / (dll + ".def")
        library_path = out / (dll + ".lib")
        definition.write_bytes(("LIBRARY " + dll + "\nEXPORTS\n" + "\n".join(names) + "\n").encode())
        command([tools["lld-link"], "/lib", "/machine:x64", "/def:" + str(definition),
                 "/out:" + str(library_path)])
        libraries.append(library_path)
    obj = out / "print1413.obj"
    exe = out / "print1413.exe"
    command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2", "-Wall", "-Wextra",
             "-Werror", "-ffreestanding", "-fno-builtin", "-fno-stack-protector", "-c",
             ROOT / "tests/m14/print1413_probe.c", "-o", obj])
    command([tools["lld-link"], "/nodefaultlib", "/timestamp:0", "/subsystem:console",
             "/entry:entry", "/dynamicbase", "/fixed:no", "/out:" + str(exe), obj, *libraries])
    return exe


def main():
    stage = ROOT / "build/m14-native" / REVISION
    out = stage / "print-spool"
    out.mkdir(parents=True, exist_ok=True)
    c.OUT = out
    fixture = build(out)
    manifest = json.loads(ui.manifest_path12().read_bytes())
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == manifest["build_id"]
    source = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{REVISION}-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, source, "m1413-print-spool")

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
        task(guest, pointer, 12003, timeout=900)

    volume = StoppedDisk(disk, library())
    try:
        volume.put("/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}/7zFM.exe",
                   fixture.read_bytes())
    finally:
        volume.close()

    with boot("print-spool") as guest:
        pointer = desktop(guest)
        task(guest, pointer, 12005)
        baseline_pages = f.stats(guest)[0]
        marker = len(guest.log())
        text = task(guest, pointer, 12100)
        assert "M1413_PRINT_SPOOL_PASS" in text, text
        retained_pages = f.stats(guest)[0] - baseline_pages
        assert retained_pages == 0
        (out / "caller-output.txt").write_text(text, encoding="utf-8")
        (out / "serial.log").write_text(guest.log()[marker:], encoding="utf-8")
    report = dict(passed=True, build_id=manifest["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=hashlib.sha256(fixture.read_bytes()).hexdigest(),
                  scope="Winspool staging, quota, abort, stale handle and teardown",
                  rejected_cleartext_queue=True, rejected_non_pdf=True, print_submitted=False,
                  retained_pages=retained_pages)
    (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
