"""Verify exact VirGL render or compute readback in QEMU."""
import argparse
import json
import os
import re
import secrets
from pathlib import Path
import sys

import replay7

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--image-revision", default="stage13virgl",
                    choices=("stage13virgl", "stage13virglab", "stage13compute", "stage13rect", "stage13gpuword"))
parser.add_argument("--seed", type=int, help="Reproduce a seeded compute case")
args = parser.parse_args()
revision = args.image_revision
rect = revision == "stage13rect"
paired = revision in ("stage13virglab", "stage13rect")
fences = 10 if rect else 7
seeded = revision == "stage13gpuword"
compute = seeded or revision == "stage13compute"
if args.seed is not None and (not seeded or not 0 <= args.seed <= 65535):
    parser.error("--seed requires stage13gpuword and a value from 0 to 65535")
seed = args.seed if args.seed is not None else (1 + secrets.randbelow(65535) if seeded else 0)
if compute:
    command = f"gpu compute {seed}" if seeded else "gpu compute"
    expected_marker = "M1413_VIRGL_COMPUTE words=4 values=0x3f800000,0x3f800001,0x3f800002,0x3f800003 fences=5"
    terminal_marker = b"VirtIO GPU verified four compute results."
else:
    command = "gpu selftest"
    expected_marker = (f"M1413_VIRGL_CONTEXTS contexts=2 verified_pixels=48 fences={fences}" if paired else
                       "M1413_VIRGL_RENDER pixels=16 bgra=0xffff0000 fences=2")
    terminal_marker = (b"VirtIO GPU verified both contexts and independent teardown." if paired else
                       b"VirtIO GPU rendered and returned 16 verified pixels.")
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7", "EngacerOS-M14" + revision.upper()),
                             ("m14stage7", "m14" + revision)))
sys.meta_path.insert(0, replay7.ReplayLoader())
from window144_native import ROOT, c, clone, f, t, ui


def main():
    stage = ROOT / "build/m14-native" / revision
    out = stage / "virgl-native"
    out.mkdir(parents=True, exist_ok=True)
    c.OUT = out
    manifest = json.loads(ui.manifest_path12().read_bytes())
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    if not (baseline["passed"] and baseline["build_id"] == manifest["build_id"]):
        raise AssertionError("VirGL acceptance check failed")
    source = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{revision}-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, source, "m1413-virgl")
    gpu = "virtio-gpu-gl-pci"
    profile = {"without_gpu": [], "virgl": ["-device", gpu]}
    results = {}
    for label, extra in profile.items():
        vm = ui.guest(work / label, disk, media="installed", ready="M7_DESKTOP_READY", ram=128, extra=extra)
        if extra:
            vm.args[vm.args.index("-display")+1] = "egl-headless"
        ui.s.normal_boot(vm)
        with vm as guest:
            pointer = ui.Pointer(guest)
            pointer.drain()
            c.key(guest, "esc")
            t.close_all(guest, pointer)
            t.launch(guest, pointer, "terminal", 7)
            pages_before = f.stats(guest)[0]
            marker = len(guest.log())
            try:
                c.type_text(guest, command)
                c.key(guest, "ret")
                pointer.drain()
                terminal = bytes(t.app_view(guest).text)
                log = guest.log()[marker:]
                if label == "virgl":
                    if seeded:
                        match = re.search(r"^M1413_VIRGL_COMPUTE seed=(0x[0-9a-f]+) values=((?:0x[0-9a-f]+,)*0x[0-9a-f]+) fences=(0x[0-9a-f]+)$",
                                          log, re.MULTILINE)
                        if not match:
                            raise AssertionError(log)
                        measured_seed = int(match[1], 16)
                        measured_words = [int(value, 16) for value in match[2].split(",")]
                        measured_fences = int(match[3], 16)
                        if (measured_seed != seed or measured_words != [0x3f800000 + seed + i for i in range(4)]
                                or measured_fences != 5):
                            raise AssertionError(match[0])
                    elif expected_marker not in log:
                        raise AssertionError(log)
                    if not (terminal_marker in terminal):
                        raise AssertionError(terminal)
                    if rect:
                        if not ("M1413_GPU_RECT verified_pixels=16" in log):
                            raise AssertionError(log)
                else:
                    if ("M1413_VIRGL_COMPUTE" if seeded else expected_marker) in log:
                        raise AssertionError("VirGL acceptance check failed")
                    if not (b"No secondary VirtIO GPU was found." in terminal):
                        raise AssertionError(terminal)
                retained = f.stats(guest)[0] - pages_before
                if not (retained == 0):
                    raise AssertionError(retained)
                results[label] = {"retained_dma_or_mapping_pages": retained}
            except Exception:
                # Read host renderer diagnostics after the owned VM has stopped.
                if guest.process.poll() is None:
                    guest.qmp("quit")
                    guest.process.wait(timeout=5)
                (out / (label + "-qemu-stderr.log")).write_bytes(guest.process.stderr.read())
                raise
            finally:
                (out / (label + ".log")).write_text(guest.log()[marker:], encoding="utf-8")
    report = dict(passed=True, build_id=manifest["build_id"], iso_sha256=baseline["iso_sha256"],
                  device=gpu, display="egl-headless with separate console VGA", profiles=results)
    if seeded:
        report.update(scope="Native VirGL compute self-test", seed=measured_seed,
                      compute_invocations=len(measured_words), readback_uint32=measured_words,
                      device_fences=measured_fences)
    elif compute:
        report.update(compute_invocations=4, readback_uint32=[0x3f800000, 0x3f800001, 0x3f800002, 0x3f800003], device_fences=5)
    elif paired:
        report.update(readback_pixels=48, expected_bgra=["0xffff0000", "0xff00ff00"],
                      device_fences=fences, retained_second_context_after_first_teardown=True)
        if rect:
            report.update(rect_readback_pixels=16, rect_changed_pixels=2, rect_bgra="0xff0000ff")
    else:
        report.update(readback_pixels=16, expected_bgra="0xffff0000", device_fences=2)
    (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
