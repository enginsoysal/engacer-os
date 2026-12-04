"""Run native Winspool staging and rejection checks on an owned QEMU guest."""
import argparse
from contextlib import nullcontext
import hashlib
import json
import os
from pathlib import Path
import sys

import replay7
from print1413_endpoint import printer, sample_pdf

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--submit", action="store_true", help="Send the fixture PDF to an owned loopback IPPS printer")
parser.add_argument("--prepared", type=Path, help="Reuse a stopped owned fixture disk from this test")
parser.add_argument("--job-control", action="store_true", help="Query and delete submitted jobs")
parser.add_argument("--image-revision", choices=("stage13device", "stage13devipps"),
                    help="Run the probe on the device generation image or its IPPS test profile")
args = parser.parse_args()
if args.job_control and not args.submit:
    parser.error("--job-control requires --submit")
if args.image_revision == "stage13device" and args.submit:
    parser.error("--submit requires an image built with the loopback printer trust profile")
submit = args.submit
REVISION = args.image_revision or ("stage13job" if args.job_control else "stage13ipps" if submit else "stage13spool")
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
    if args.job_control:
        exports["winspool.drv"] += ("GetJobW", "SetJobW")
    for dll, names in exports.items():
        definition = out / (dll + ".def")
        library_path = out / (dll + ".lib")
        definition.write_bytes(("LIBRARY " + dll + "\nEXPORTS\n" + "\n".join(names) + "\n").encode())
        command([tools["lld-link"], "/lib", "/machine:x64", "/def:" + str(definition),
                 "/out:" + str(library_path)])
        libraries.append(library_path)
    obj = out / "print1413.obj"
    exe = out / "print1413.exe"
    flags = []
    if submit:
        literal = ",".join(str(byte) for byte in sample_pdf())
        (out / "sample1413.inc").write_text("static const unsigned char sample1413[]={" + literal + "};\n",
                                         encoding="ascii")
        flags = ["-DPRINT1413_SUBMIT", "-I", out]
    if args.job_control:
        flags.append("-DPRINT1413_JOB_CONTROL")
    command([tools["clang"], "--target=x86_64-pc-windows-msvc", *flags, "-O2", "-Wall", "-Wextra",
             "-Werror", "-ffreestanding", "-fno-builtin", "-fno-stack-protector", "-c",
             ROOT / "tests/m14/print1413_probe.c", "-o", obj])
    command([tools["lld-link"], "/nodefaultlib", "/timestamp:0", "/subsystem:console",
             "/entry:entry", "/dynamicbase", "/fixed:no", "/out:" + str(exe), obj, *libraries])
    return exe


def main():
    stage = ROOT / "build/m14-native" / REVISION
    out = stage / ("print-submit" if submit else "print-spool")
    out.mkdir(parents=True, exist_ok=True)
    c.OUT = out
    fixture = build(out)
    manifest = json.loads(ui.manifest_path12().read_bytes())
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == manifest["build_id"]
    source = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{REVISION}-compact"
              / baseline["owned_fixture"] / "owned.img")
    if args.prepared:
        own = Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m1413-print-spool"
        source = args.prepared.resolve(strict=True)
        assert source.is_relative_to(own.resolve()) and source.name == "owned.img"
    work, disk, _ = clone(ui, source, "m1413-print-spool")

    def boot(name):
        extra = []
        if submit and name == "print-spool":
            extra = ["-cpu", "max,x2apic=off", "-rtc", "base=utc,clock=host",
                     "-netdev", "user,id=printnet", "-device",
                     "e1000,id=printcard,netdev=printnet,mac=52:54:00:12:34:56",
                     "-object", f"filter-dump,id=printcapture,netdev=printnet,file={out / 'network.pcap'}"]
        guest = ui.guest(work / name, disk, media="installed", ready="M7_DESKTOP_READY", ram=128, extra=extra)
        ui.s.normal_boot(guest)
        return guest

    def desktop(guest):
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "windows apps", 19)
        return pointer

    if not args.prepared:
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

    control = [] if args.job_control else None
    endpoint = printer(ROOT / "build/m14-native/stage13ipps/fixture", out, control) if submit else nullcontext([])
    with endpoint as jobs, boot("print-spool") as guest:
        if submit:
            guest.wait("M7_DHCP_CONFIGURED", timeout=120)
        pointer = desktop(guest)
        task(guest, pointer, 12005)
        baseline_pages = f.stats(guest)[0]
        marker = len(guest.log())
        try:
            text = task(guest, pointer, 12100)
        finally:
            (out / "serial.log").write_text(guest.log()[marker:], encoding="utf-8")
        expected = "M1413_PRINT_SUBMITTED_PASS" if submit else "M1413_PRINT_SPOOL_PASS"
        assert expected in text, text
        retained_pages = f.stats(guest)[0] - baseline_pages
        assert retained_pages == 0
        (out / "caller-output.txt").write_text(text, encoding="utf-8")
    report = dict(passed=True, build_id=manifest["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=hashlib.sha256(fixture.read_bytes()).hexdigest(),
                  scope="Winspool staging, quota, abort, stale handle and teardown",
                  rejected_cleartext_queue=True, rejected_non_pdf=True, print_submitted=submit,
                  retained_pages=retained_pages)
    if submit:
        assert len(jobs) == (2 if args.job_control else 1), jobs
        assert all(job["tls"] == "TLSv1.2" for job in jobs), jobs
        assert (out / "received.pdf").read_bytes() == sample_pdf()
        report["scope"] = "Native Windows Winspool submission to an owned loopback IPPS endpoint"
        report["printer_job"] = jobs[0]
        if args.job_control:
            assert control == [{"operation": 9, "printer_job_id": 1}, {"operation": 8, "printer_job_id": 1},
                               {"operation": 9, "printer_job_id": 2}], control
            report["job_control"] = control
            report["printer_reported_completed"] = True
    (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
