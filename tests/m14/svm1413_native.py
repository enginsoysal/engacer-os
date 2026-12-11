"""Verify the fixed guest payload on the native Engacer SVM entry path."""
import argparse
import json
import os
from pathlib import Path
import sys

import replay7

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--preemption", action="store_true")
parser.add_argument("--image-revision", default="stage13svm",
                    choices=("stage13svm", "stage13svmfault", "stage13whp"))
args = parser.parse_args()
revision = args.image_revision
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7", "EngacerOS-M14" + revision.upper()),
                             ("m14stage7", "m14" + revision)))
sys.meta_path.insert(0, replay7.ReplayLoader())
from window144_native import ROOT, c, clone, f, t, ui


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def main():
    stage = ROOT / "build/m14-native" / revision
    out = stage / "svm-native"
    out.mkdir(parents=True, exist_ok=True)
    report_path = out / "results.json"
    report_path.unlink(missing_ok=True)
    c.OUT = out
    manifest = json.loads(ui.manifest_path12().read_bytes())
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    require(baseline["passed"] and baseline["build_id"] == manifest["build_id"], 'Baseline failed or build ID differs from the manifest')
    iso_name = ui.IMAGE12 + ".iso"
    require(baseline["iso_sha256"] == manifest["artifacts"][iso_name]["sha256"]
            == ui.q.digest(ROOT / "dist" / iso_name),
            "The SVM baseline does not belong to the verified ISO")
    source = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{revision}-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, source, "m1413-svm")
    results = {}
    for label, cpu in (("absent", "max,svm=off,x2apic=off"),
                       ("nested", "max,vendor=AuthenticAMD,svm=on,npt=on,x2apic=off")):
        vm = ui.guest(work / label, disk, media="installed", ready="M7_DESKTOP_READY",
                      ram=128, extra=["-cpu", cpu])
        ui.s.normal_boot(vm)
        vm.args.append("-no-reboot")
        with vm as guest:
            pointer = ui.Pointer(guest)
            pointer.drain()
            c.key(guest, "esc")
            t.close_all(guest, pointer)
            t.launch(guest, pointer, "terminal", 7)
            pages_before = f.stats(guest)[0]
            marker = len(guest.log())
            try:
                c.type_text(guest, "svm selftest")
                c.key(guest, "ret")
                pointer.drain()
                terminal = bytes(t.app_view(guest).text)
                log = guest.log()[marker:]
                if label == "nested":
                    expected = "M1413_SVM_TEST exit=0x0000000000000078 result=0x000000000000141a"
                    if args.preemption:
                        expected += " bx=0x000000000000141a"
                    require(expected in log, 'Nested guest did not report the expected HLT exit and result')
                    require(b"SVM guest ran, returned the expected result" in terminal, 'Terminal did not confirm the expected nested guest result')
                    if args.preemption:
                        require("M1413_SVM_DEVICE_TEST port_exit=0x000000000000007b msr_exit=0x000000000000007c" in log, 'Expected port and MSR exits were absent')
                    if revision in ("stage13svmfault", "stage13whp"):
                        require("M1413_SVM_MEMORY_TEST exit=0x0000000000000400 address=0x0000000000001000" in log, 'Expected nested page fault at address 0x1000 was absent')
                else:
                    require("M1413_SVM_TEST" not in log, 'Guest ran with SVM disabled')
                    require(b"AMD SVM is unavailable." in terminal or b"AMD SVM CPUID leaves are unavailable." in terminal, 'Terminal did not report SVM unavailable')
                if args.preemption and label == "nested":
                    c.type_text(guest, "svm preempt")
                    c.key(guest, "ret")
                    pointer.drain()
                    require("M1413_SVM_IRQ_TEST exit=0x0000000000000060" in guest.log()[marker:], 'Expected external interrupt exit was absent')
                    require(b"SVM guest returned control on a host interrupt." in bytes(t.app_view(guest).text), 'Terminal did not report interrupt preemption')
                retained = f.stats(guest)[0] - pages_before
                require(retained == 0, 'Guest page count did not return to baseline')
                results[label] = {"cpu": cpu, "retained_guest_pages": retained}
            finally:
                (out / (label + ".log")).write_text(guest.log()[marker:], encoding="utf-8")
    report = dict(passed=True, build_id=manifest["build_id"], iso_sha256=baseline["iso_sha256"],
                  guest_ax=0x141A, guest_exit="HLT", cpu_profiles=results)
    if args.preemption:
        report["host_interrupt_preempted_guest"] = True
        report["device_intercepts"] = {"port_read": 0x7b, "msr_read": 0x7c}
    if revision in ("stage13svmfault", "stage13whp"):
        report["nested_page_fault"] = {"unmapped_read_address": 4096, "exit_code": 0x400}
    report_path.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
