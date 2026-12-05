"""Run native Winspool staging and rejection checks on an owned QEMU guest."""
import argparse
from contextlib import nullcontext
from datetime import datetime, timedelta, timezone
import hashlib
import json
import os
from pathlib import Path
import secrets
import struct
import tempfile
import sys

import replay7
from print1413_capture import inspect_capture
from print1413_endpoint import HOST, PORT, printer, sample_pdf

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--submit", action="store_true", help="Send the fixture PDF to an owned loopback IPPS printer")
parser.add_argument("--prepared", type=Path, help="Reuse a stopped owned fixture disk from this test")
parser.add_argument("--job-control", action="store_true", help="Query and delete submitted jobs")
parser.add_argument("--image-revision", choices=("stage13device", "stage13devipps", "stage13cancelip", "stage13audit", "stage13jobmeta"),
                    help="Run the probe on the device generation image or its IPPS test profile")
parser.add_argument("--two-apps", action="store_true", help="Check isolated print jobs under 7-Zip and Notepad++")
parser.add_argument("--cancel-active", action="store_true", help="Abort a pending IPPS transfer and print again")
parser.add_argument("--untrusted-first", action="store_true", help="Reject an untrusted TLS peer before testing both print owners")
args = parser.parse_args()
if args.untrusted_first and not args.two_apps:
    parser.error("--untrusted-first requires --two-apps")
if args.cancel_active and (not args.submit or args.job_control or args.two_apps):
    parser.error("--cancel-active requires --submit without other print modes")
if args.two_apps and not args.job_control:
    parser.error("--two-apps requires --submit --job-control")
if args.job_control and not args.submit:
    parser.error("--job-control requires --submit")
if args.image_revision in ("stage13device", "stage13audit") and args.submit:
    parser.error("--submit requires an image built with the loopback printer trust profile")
if args.image_revision == "stage13jobmeta" and not args.job_control:
    parser.error("stage13jobmeta requires --submit --job-control for the metadata case")
submit = args.submit
REVISION = args.image_revision or ("stage13devipps" if args.two_apps else "stage13job" if args.job_control else
                                   "stage13ipps" if submit else "stage13spool")
observe_spool = REVISION == "stage13audit" and not submit
replay7.REPLACEMENTS.extend((
    ("EngacerOS-M14STAGE7", "EngacerOS-M14" + REVISION.upper()),
    ("m14stage7", "m14" + REVISION),
))
sys.meta_path.insert(0, replay7.ReplayLoader())
from window144_native import ROOT, StoppedDisk, c, clone, f, library, output, t, task, ui
sys.path.insert(0, str(ROOT / "tools/build"))
from m1 import command, pinned_tools


def require(condition, detail):
    if not condition:
        raise AssertionError(detail)


def build(out, pdf=None):
    out.mkdir(parents=True, exist_ok=True)
    tools = pinned_tools()
    libraries = []
    exports = {
        "winspool.drv": ("OpenPrinterW", "StartDocPrinterW", "WritePrinter", "EndDocPrinter",
                         "AbortPrinter", "ClosePrinter"),
        "kernel32.dll": ("GetLastError", "GetStdHandle", "WriteFile", "ExitProcess"),
    }
    if observe_spool:
        exports["kernel32.dll"] += ("Sleep",)
    if args.job_control:
        exports["winspool.drv"] += ("GetJobW", "SetJobW")
    if args.cancel_active:
        exports["kernel32.dll"] += ("CreateThread", "WaitForSingleObject", "GetExitCodeThread", "CloseHandle", "Sleep")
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
    if submit or observe_spool:
        literal = ",".join(str(byte) for byte in (sample_pdf() if pdf is None else pdf))
        (out / "sample1413.inc").write_text("static const unsigned char sample1413[]={" + literal + "};\n",
                                         encoding="ascii")
        flags = ["-DPRINT1413_SUBMIT" if submit else "-DPRINT1413_OBSERVE_SPOOL", "-I", out]
    if args.job_control:
        flags.append("-DPRINT1413_JOB_CONTROL")
    if args.cancel_active:
        flags.append("-DPRINT1413_CANCEL_ACTIVE")
    command([tools["clang"], "--target=x86_64-pc-windows-msvc", *flags, "-O2", "-Wall", "-Wextra",
             "-Werror", "-ffreestanding", "-fno-builtin", "-fno-stack-protector", "-c",
             ROOT / "tests/m14/print1413_probe.c", "-o", obj])
    command([tools["lld-link"], "/nodefaultlib", "/timestamp:0", "/subsystem:console",
             "/entry:entry", "/dynamicbase", "/fixed:no", "/out:" + str(exe), obj, *libraries])
    return exe


def write_result(out, report):
    temporary = out / "results.json.tmp"
    temporary.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    temporary.replace(out / "results.json")


def untrusted_certificate(directory):
    from cryptography import x509
    from cryptography.hazmat.primitives import hashes, serialization
    from cryptography.hazmat.primitives.asymmetric import rsa
    from cryptography.x509.oid import NameOID

    key = rsa.generate_private_key(public_exponent=65537, key_size=2048)
    subject = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, HOST)])
    now = datetime.now(timezone.utc)
    certificate = (x509.CertificateBuilder().subject_name(subject).issuer_name(subject)
                   .public_key(key.public_key()).serial_number(x509.random_serial_number())
                   .not_valid_before(now - timedelta(days=1)).not_valid_after(now + timedelta(days=1))
                   .add_extension(x509.SubjectAlternativeName([x509.DNSName(HOST)]), critical=False)
                   .sign(key, hashes.SHA256()))
    (directory / "peer.pem").write_bytes(certificate.public_bytes(serialization.Encoding.PEM))
    (directory / "peer-private.pem").write_bytes(key.private_bytes(
        serialization.Encoding.PEM, serialization.PrivateFormat.PKCS8, serialization.NoEncryption()))
    return certificate.fingerprint(hashes.SHA256()).hex()


def main():
    stage = ROOT / "build/m14-native" / REVISION
    out = stage / ("print-two-apps" if args.two_apps else "print-cancel-active" if args.cancel_active else
                   "print-submit" if submit else "print-spool")
    out.mkdir(parents=True, exist_ok=True)
    write_result(out, dict(passed=False, state="running", revision=REVISION))
    try:
        run_test(stage, out)
    except Exception as error:
        write_result(out, dict(passed=False, state="failed", revision=REVISION, error=ui.q.clean(str(error))))
        raise


def run_test(stage, out):
    c.OUT = out
    app_a = "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"
    app_b = "/Applications/Windows/{A23B657D-838B-4C9B-8F9D-386E50C1A76B}"
    if args.two_apps:
        pdf_a = sample_pdf(b"Engacer audit App A " + secrets.token_hex(16).encode("ascii"))
        pdf_b = sample_pdf(b"Engacer audit App B " + secrets.token_hex(16).encode("ascii"))
        fixture = build(out, pdf_a)
        second_fixture = build(out / "notepad", pdf_b)
    else:
        spool_payload = secrets.token_bytes(8193) if observe_spool else None
        fixture = build(out, spool_payload)
        second_fixture = None
    manifest = json.loads(ui.manifest_path12().read_bytes())
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    iso_name = ui.IMAGE12 + ".iso"
    require(baseline["passed"] and baseline["build_id"] == manifest["build_id"]
            and baseline["iso_sha256"] == manifest["artifacts"][iso_name]["sha256"]
            and baseline["iso_sha256"] == ui.q.digest(ROOT / "dist" / iso_name),
            "The installed print baseline does not belong to the verified ISO")
    source = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{REVISION}-compact"
              / baseline["owned_fixture"] / "owned.img")
    if args.prepared:
        own = Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m1413-print-spool"
        source = args.prepared.resolve(strict=True)
        require(source.is_relative_to(own.resolve()) and source.name == "owned.img", 'Prepared input is outside the owned printer fixture directory')
    work, disk, _ = clone(ui, source, "m1413-print-spool")

    captures = []

    def boot(name):
        extra = []
        if submit and name != "install-product":
            capture = out / (name + "-network.pcap")
            captures.append(capture)
            extra = ["-cpu", "max,x2apic=off", "-rtc", "base=utc,clock=host",
                     "-netdev", "user,id=printnet", "-device",
                     "e1000,id=printcard,netdev=printnet,mac=52:54:00:12:34:56",
                     "-object", f"filter-dump,id=printcapture,netdev=printnet,file={capture}"]
        guest = ui.guest(work / name, disk, media="installed", ready="M7_DESKTOP_READY", ram=128, extra=extra)
        ui.s.normal_boot(guest)
        return guest

    def desktop(guest):
        guest.wait("M7_DESKTOP_READY build=" + baseline["build_id"])
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "windows apps", 19)
        return pointer

    def select(guest, pointer, path):
        index = f.entries(guest)[path]["index"]
        for _ in range(128):
            if any(row[5] == 55000 + index for row in f.controls(guest)):
                pointer.desktop(55000 + index, True)
                return
            pointer.desktop(54023, True)
        raise AssertionError("Missing picker entry " + path)

    def choose_product(guest, pointer, root):
        pointer.desktop(12208, True)
        entries = f.entries(guest)
        roots = sorted((path for path in (app_a, app_b) if path in entries),
                       key=lambda path: entries[path]["index"])
        pointer.desktop(12200 + roots.index(root), True)

    if args.two_apps and not args.prepared:
        package = "npp.8.9.9.1.Installer.x64.msi"
        download = "/Users/Owner/Downloads/" + package
        package_path = Path(os.environ["LOCALAPPDATA"]) / "EngacerOS/Research/M14/0" / package
        volume = StoppedDisk(disk, library())
        try:
            volume.put(download, package_path.read_bytes())
        finally:
            volume.close()

    if not args.prepared:
        with boot("install-product") as guest:
            pointer = desktop(guest)
            pointer.desktop(12001, True)
            task(guest, pointer, 12003, timeout=900)
            if args.two_apps:
                pointer.desktop(12013, True)
                pointer.desktop(54019, True)
                c.key(guest, "ctrl", "a")
                c.type_text(guest, "/Users/Owner/Downloads")
                c.key(guest, "ret")
                select(guest, pointer, download)
                pointer.desktop(54011, True)
                require("M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" in task(guest, pointer, 12000), 'Native MSI preview did not complete successfully')
                pointer.desktop(12001, True)
                task(guest, pointer, 12003, timeout=900)
                require(app_b + "/product.bin" in f.entries(guest), "The second app's installed record is missing")

        volume = StoppedDisk(disk, library())
        try:
            volume.put(app_a + "/7zFM.exe", fixture.read_bytes())
            if second_fixture:
                volume.put(app_b + "/Print1413.exe", second_fixture.read_bytes())
        finally:
            volume.close()

    control = [] if args.job_control else None
    expected_titles = ("M14.13 print probe", "Second M14.13 print probe") if REVISION == "stage13jobmeta" else None
    if args.two_apps:
        titles = expected_titles * 4 if expected_titles else None
        spool_symbols = ("print_jobs1413", "current_transfer", "print_titles1413") if titles else ("print_jobs1413", "current_transfer")
        expected = [pdf_a, pdf_a, pdf_b, pdf_b, pdf_b, pdf_b, pdf_b, pdf_b]
        measurements = []

        def windows_transition_pages(guest):
            address, size = ui.symbol("entry_pt", installed=True)
            page_table = int.from_bytes(ui.memory(guest, address, size), "little")
            # TRAP8 is KERNEL_STACK plus 0x80000.
            first_entry = (0xffff800000081000 >> 12) & 511
            entries = ui.memory(guest, page_table + first_entry * 8, 4 * 8)
            return sum(bool(entries[offset] & 1) for offset in range(0, len(entries), 8))

        def run_print(guest, pointer, root):
            choose_product(guest, pointer, root)
            pointer.desktop(12301, True)
            select(guest, pointer, root + ("/7zFM.exe" if root == app_a else "/Print1413.exe"))
            first = len(jobs)
            pages = f.stats(guest)[0]
            transition_before = windows_transition_pages(guest)
            text = task(guest, pointer, 54011)
            require("M1413_PRINT_SUBMITTED_PASS" in text, text)
            retained = f.stats(guest)[0] - pages
            transition_after = windows_transition_pages(guest)
            require(transition_before in (0, 4) and transition_after == 4, 'The measured Windows transition-stack pages differ')
            transition_pages = transition_after - transition_before
            require(retained == transition_pages, (retained, transition_before))
            for symbol in spool_symbols:
                address, size = ui.symbol(symbol, installed=True)
                require(ui.memory(guest, address, size) == bytes(size), symbol)
            require(len(jobs) == first + 2, jobs)
            measurements.append(dict(app_id=root.rsplit("/", 1)[1], printer_job_ids=[first + 1, first + 2],
                                     spool_and_transfer_reclaimed=True, guest_page_delta=retained,
                                     windows_transition_pages=transition_pages))

        certs = ROOT / "build/m14-native/stage13ipps/fixture"
        rejection = None
        if args.untrusted_first:
            with tempfile.TemporaryDirectory(prefix="untrusted-ipps-", dir=work) as directory:
                untrusted = Path(directory)
                fingerprint = untrusted_certificate(untrusted)
                with printer(untrusted, out, documents=expected, job_names=titles) as rejected_jobs:
                    with boot("print-untrusted") as guest:
                        guest.wait("M7_DHCP_CONFIGURED", timeout=120)
                        pointer = desktop(guest)
                        choose_product(guest, pointer, app_a)
                        pointer.desktop(12301, True)
                        select(guest, pointer, app_a + "/7zFM.exe")
                        marker = len(guest.log())
                        pointer.desktop(54011, True, settle=False)
                        guest.wait("M8_CPL3_CREATED", marker)
                        guest.wait("M8_JOB_FAILED", marker)
                        pointer.drain()
                        address, _ = ui.symbol("info8", installed=True)
                        state, _, exit_code = struct.unpack("<III", ui.memory(guest, address, 12))
                        require((state, exit_code) == (3, 102), (state, exit_code))
                        for symbol in spool_symbols:
                            address, size = ui.symbol(symbol, installed=True)
                            require(ui.memory(guest, address, size) == bytes(size), symbol)
                require(not rejected_jobs, "The untrusted endpoint received a submitted PDF")
                traffic = inspect_capture(captures.pop(), PORT)
                require(traffic["outgoing_tcp_payload_frames"] and traffic["incoming_tcp_payload_frames"],
                        "The untrusted endpoint was not contacted in both directions")
                rejection = dict(certificate_sha256=fingerprint, application_exit=exit_code,
                                 accepted_jobs=len(rejected_jobs), spool_and_transfer_reclaimed=True,
                                 network_capture=traffic)

        with printer(certs, out, control, expected, job_names=titles) as jobs:
            with boot("print-spool") as guest:
                guest.wait("M7_DHCP_CONFIGURED", timeout=120)
                pointer = desktop(guest)
                run_print(guest, pointer, app_a)
                run_print(guest, pointer, app_b)
                choose_product(guest, pointer, app_a)
                pointer.desktop(12002, True)
                task(guest, pointer, 12003, timeout=600)
                require(app_a + "/product.bin" not in f.entries(guest), "The removed app's installed record remains present")
                run_print(guest, pointer, app_b)
            with boot("print-reboot") as guest:
                guest.wait("M7_DHCP_CONFIGURED", timeout=120)
                run_print(guest, desktop(guest), app_b)
        require([job["sha256"] for job in jobs] == [hashlib.sha256(pdf).hexdigest() for pdf in expected], 'The endpoint received different PDF byte hashes')
        require(all(job["tls"] == "TLSv1.2" for job in jobs), 'The endpoint did not negotiate TLS 1.2')
        require(control == [{"operation": operation, "printer_job_id": job + step}
                           for job in range(1, 9, 2) for operation, step in ((9, 0), (8, 0), (9, 1))], 'IPP querying and cancellation did not target the expected jobs')
        network = [inspect_capture(path, PORT) for path in captures]
        require(len(network) == 2 and all(r["outgoing_tcp_payload_frames"] and r["incoming_tcp_payload_frames"]
                                         for r in network), "Both print boots must have real printer TCP traffic")
        report = dict(passed=True, build_id=manifest["build_id"], iso_sha256=baseline["iso_sha256"],
                      runs=measurements, printer_jobs=jobs, job_control=control, network_captures=network,
                      expected_pdf_sha256=[hashlib.sha256(pdf_a).hexdigest(), hashlib.sha256(pdf_b).hexdigest()],
                      app_b_printed_after_app_a_removal_and_reboot=True)
        if rejection is not None:
            report["untrusted_certificate_rejection"] = rejection
        write_result(out, report)
        print(json.dumps(report, indent=2))
        return
    observed_spool = {}
    def inspect_spool(guest):
        if observed_spool or "M1413_PRINT_SPOOL_STAGED" not in output(guest):
            return
        layout = struct.Struct("<18Q6I1024s")
        address, size = ui.symbol("print_jobs1413", installed=True)
        require(size % layout.size == 0, "Unexpected kernel spool layout")
        slots = [slot for slot in layout.iter_unpack(ui.memory(guest, address, size)) if slot[0]]
        require(len(slots) == 1, "The probe should be the sole spool owner")
        job = slots[0]
        pages = [page for page in job[2:18] if page]
        require(job[18] == len(spool_payload) and len(pages) == 3, "The staging size or page count differs")
        staged = b"".join(ui.memory(guest, page, min(4096, len(spool_payload)-4096*index))
                          for index, page in enumerate(pages))
        require(staged == spool_payload, "The actual kernel spool bytes differ")
        observed_spool.update(staged_sha256=hashlib.sha256(staged).hexdigest(),
                              staged_bytes=len(staged), staged_pages=len(pages))

    interrupted = [] if args.cancel_active else None
    endpoint = (printer(ROOT / "build/m14-native/stage13ipps/fixture", out, control,
                        interrupted=interrupted, job_names=expected_titles)
                if submit else nullcontext([]))
    with endpoint as jobs, boot("print-spool") as guest:
        if submit:
            guest.wait("M7_DHCP_CONFIGURED", timeout=120)
        pointer = desktop(guest)
        task(guest, pointer, 12005)
        baseline_pages = f.stats(guest)[0]
        marker = len(guest.log())
        try:
            text = task(guest, pointer, 12100, observe=inspect_spool if observe_spool else None)
        finally:
            (out / "serial.log").write_text(guest.log()[marker:], encoding="utf-8")
        expected = "M1413_PRINT_SUBMITTED_PASS" if submit else "M1413_PRINT_SPOOL_PASS"
        require(expected in text, text)
        if observe_spool:
            require(observed_spool, "The staged buffer was never independently observed")
            for symbol in ("print_jobs1413", "current_transfer"):
                address, size = ui.symbol(symbol, installed=True)
                require(ui.memory(guest, address, size) == bytes(size), f"Unreleased {symbol}")
            observed_spool["kernel_slots_and_transfer_clear_after_abort_and_close"] = True
        retained_pages = f.stats(guest)[0] - baseline_pages
        require(retained_pages == 0, 'The print operation retained additional pages')
        (out / "caller-output.txt").write_text(text, encoding="utf-8")
    report = dict(passed=True, build_id=manifest["build_id"], iso_sha256=baseline["iso_sha256"],
                  fixture_sha256=hashlib.sha256(fixture.read_bytes()).hexdigest(),
                  scope="Winspool staging, quota, abort, stale handle and teardown",
                  rejected_cleartext_queue=True, rejected_non_pdf=True, print_submitted=submit,
                  retained_pages=retained_pages)
    if observe_spool:
        report["independent_spool_observation"] = observed_spool
    if submit:
        require(len(jobs) == (2 if args.job_control else 1), jobs)
        require(all(job["tls"] == "TLSv1.2" for job in jobs), jobs)
        require((out / "received.pdf").read_bytes() == sample_pdf(), 'The received PDF bytes differ')
        report["scope"] = "Native Windows Winspool submission to an owned loopback IPPS endpoint"
        report["printer_job"] = jobs[0]
        if expected_titles is not None:
            require(tuple(job["job_name"] for job in jobs) == expected_titles, jobs)
            report["job_metadata"] = jobs
        if args.cancel_active:
            require(interrupted == [hashlib.sha256(sample_pdf()).hexdigest()], interrupted)
            report.update(cancelled_during_pending_response=True, end_doc_error=995,
                          same_handle_print_after_cancel=True)
        if args.job_control:
            require(control == [{"operation": 9, "printer_job_id": 1}, {"operation": 8, "printer_job_id": 1},
                               {"operation": 9, "printer_job_id": 2}], control)
            report["job_control"] = control
            report["printer_reported_completed"] = True
    write_result(out, report)
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
