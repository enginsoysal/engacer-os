"""Exercise a real x64 late dependency while a separate installed app is active."""
import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path
import secrets
import struct
import time
from contextlib import contextmanager

parser = argparse.ArgumentParser()
parser.add_argument("--expect-corrupt-error", action="store_true")
parser.add_argument("--reuse-installed", type=Path)
args = parser.parse_args()
revision = "r261216bad" if args.expect_corrupt_error else "r261216"
image = "EngacerOS-M14" + revision.upper()
os.environ["ENGACER12_IMAGE"] = image
from dll261205_qemu import (
    A, B, ROOT, StoppedDisk, build, choose_file, files, front, install_pair, library, task, ui,
)
from helper261204_baseline_qemu import desktop
from notification1411_build import notification_probe
os.environ["ENGACER12_IMAGE"] = image

RECORD = "/.Engacer/DependencyRequest.bin"
VERSION = (1, 2, 3, 4)
RECORD_LAYOUT = struct.Struct("<Q65s3x96s6I4x")
READY = "M261216_BEFORE_LATE_LOAD"
LOADED = "M261216_LATE_LOAD_SUCCEEDED"


def product(g, p, root):
    p.desktop(12208, True)
    entries = files.entries(g)
    pair = sorted((A, B), key=lambda path: entries[path]["index"])
    p.desktop(12200 + pair.index(root), True)


def select_probe(g, p, root, leaf):
    product(g, p, root)
    p.desktop(12301, True)
    choose_file(g, p, root + "/" + leaf)


def output(g):
    address, _ = ui.symbol("info8", installed=True)
    data = ui.memory(g, address, 496 + 16384)
    return struct.unpack_from("<III", data), data[496:].split(b"\0", 1)[0].decode(errors="replace")


def slots(g):
    address, size = ui.symbol("spaces142", installed=True)
    return {i: pointer for i, (pointer,) in enumerate(
        struct.iter_unpack("<Q", ui.memory(g, address, size))) if pointer}


@contextmanager
def boot(work, disk, out, phase, build_id):
    guest = ui.guest(work / phase, disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
    ui.s.normal_boot(guest)
    try:
        with guest as g:
            assert "ENGINE_OS_KERNEL_ENTRY build=" + build_id in g.log()
            yield g
    finally:
        (out / (phase + ".log")).write_text(guest.log(), encoding="utf-8")


def seed(disk, late_probe, peer_probes, dll, dependency, previous_component=None):
    lib = library(("remove",))
    volume = StoppedDisk(disk, lib)
    try:
        if previous_component is not None:
            try:
                previous = ui.s.s.document(disk, A + RECORD, limit=RECORD_LAYOUT.size)
            except AssertionError as error:
                if not str(error).startswith("Expected persistent file not found:"):
                    raise
            else:
                leaf = RECORD_LAYOUT.unpack(previous)[2].rstrip(b"\0").decode()
                assert leaf == previous_component, (leaf, previous_component)
                assert lib.v6_remove(ctypes.byref(volume.volume), (A + RECORD).encode()) == 0
        for root in (A, B):
            volume.put(root + "/late-probe.exe", late_probe)
            volume.put(root + "/revision-late.dll", dll)
        volume.put(A + "/revision-late.dll.deps", f"x64 1.2.3.4 {dependency}\n".encode())
        # B owns the same dependency name and a valid version resource.
        volume.put(B + "/" + dependency, dll)
        for leaf, probe in peer_probes.items():
            volume.put(B + "/" + leaf, probe)
    finally:
        volume.close()


def late_failure(g, p, active_peer, dependency):
    select_probe(g, p, A, "late-probe.exe")
    offset = len(g.log())
    p.desktop(54011, True, settle=False)
    g.wait("M8_CPL3_CREATED", offset, 30)
    until = time.monotonic() + 30
    while time.monotonic() < until:
        _, console = output(g)
        if READY in console:
            break
        time.sleep(.04)
    else:
        raise TimeoutError("A never reached the point before loading its DLL")
    assert "App dependency request:" not in console
    live = slots(g)
    assert 0 in live and {i: addr for i, addr in live.items() if i} == active_peer
    g.wait("M8_JOB_FAILED", offset, 35)
    p.drain()
    (state, _, exit_code), console = output(g)
    assert state == 3 and exit_code == 126, (state, exit_code, console)
    assert console.index(READY) < console.index("App dependency request:")
    assert (f"App dependency request: {A} image=revision-late.dll component={dependency}"
            " architecture=x64 version=1.2.3.4 error=126") in console
    assert LOADED not in console and "PE source path: " + B + "/" + dependency not in console
    assert slots(g) == active_peer
    return console


def read_request(disk, component, generation):
    raw = ui.s.s.document(disk, A + RECORD, limit=RECORD_LAYOUT.size)
    actual_generation, owner_str, leaf, machine, a, b, c, d, error = RECORD_LAYOUT.unpack(raw)
    owner = owner_str.rstrip(b"\0").decode()
    expected = hashlib.sha256(
        b"/Users/Owner\0" + A.rsplit("/", 1)[1].encode() + b"\0" + struct.pack("<Q", generation)).hexdigest()
    assert (actual_generation, owner, leaf.rstrip(b"\0").decode(), machine, (a, b, c, d)) == (
        generation, expected, component, 0x8664, VERSION)
    return dict(app_id=A.rsplit("/", 1)[1], generation=generation, owner=owner, component=component,
                machine=machine, version=(a, b, c, d), error=error,
                record_sha256=hashlib.sha256(raw).hexdigest())


def build_peer(work):
    source = ROOT / "tests/m14/dependency261216_service.c"
    controls = ("OpenSCManagerW", "OpenServiceW", "CreateServiceW", "CloseServiceHandle",
                "StartServiceW", "ControlService", "QueryServiceStatus")
    return {
        "late-peer.exe": build(work / "worker", source=source, extra_flags=("-DSERVICE_WORKER",),
                               kernel_exports=("CreateEventW", "SetEvent"),
                               registry_exports=("StartServiceCtrlDispatcherW", "RegisterServiceCtrlHandlerW",
                                                 "SetServiceStatus")).read_bytes(),
        "late-peer-start.exe": build(work / "start", source=source,
                                     registry_exports=controls).read_bytes(),
        "late-peer-stop.exe": build(work / "stop", source=source, extra_flags=("-DSERVICE_STOP",),
                                    registry_exports=controls).read_bytes(),
    }


def main():
    out = ROOT / "build/m14-native/2612-16" / image
    out.mkdir(parents=True, exist_ok=True)
    desktop.c.OUT = out
    manifest = json.loads(ui.manifest_path12().read_text())
    sha = hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
    assert manifest["artifacts"][image + ".iso"]["sha256"] == sha
    assert manifest["build_revision"] == revision
    work = ui.q.new_work("m2612-16-" + revision)
    previous_component = None
    if args.reuse_installed:
        previous = args.reuse_installed.resolve()
        assert previous.parent == work.parent.resolve()
        disk = previous / "owned.img"
        assert disk.stat().st_size == 2 * 1024**3
        assert "M6_INSTALL_PASS" in (previous / "install/serial.log").read_text()
        assert "M7_DESKTOP_READY build=" + manifest["build_id"] in (previous / "install/serial.log").read_text()
        assert (previous / "install-apps/serial.log").read_text().count("M8_JOB_DONE code=0x0000000000000000") >= 3
        prior = json.loads((out / "release-acceptance.json").read_text())
        assert prior["iso_sha256"] == sha and prior["build_id"] == manifest["build_id"]
        previous_component = prior["component"]
    else:
        disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    dependency = "required-" + secrets.token_hex(5) + ".dll"
    report = dict(passed=False, build_id=manifest["build_id"], source_commit=manifest["source_commit"],
                  iso_sha256=sha, component=dependency)
    try:
        if not args.reuse_installed:
            install_pair(work, disk, out, manifest["build_id"])
        assert "M6_INSTALL_PASS" in (out / "install.log").read_text()
        probe = build(work / "late", source=ROOT / "tests/m14/dependency261216_probe.c",
                      kernel_exports=("LoadLibraryW",)).read_bytes()
        dll, _ = notification_probe(work / "peer")
        seed(disk, probe, build_peer(work), dll, dependency, previous_component)
        product_hashes = {root: hashlib.sha256(ui.s.s.document(disk, root + "/product.bin")).hexdigest()
                          for root in (A, B)}
        generation = struct.unpack("<Q", ui.s.s.document(
            disk, "/Data/Windows/InstallGenerations/" + A.rsplit("/", 1)[1], limit=8))[0]
        with boot(work, disk, out, "late", manifest["build_id"]) as g:
            p = ui.Pointer(g)
            front(g, p)
            entries = files.entries(g)
            assert all(root + RECORD not in entries for root in (A, B))
            assert A + "/" + dependency not in entries and B + "/" + dependency in entries
            select_probe(g, p, B, "late-probe.exe")
            peer_output = task(g, p, 54011)
            assert READY in peer_output and LOADED in peer_output
            assert not slots(g)
            select_probe(g, p, B, "late-peer-start.exe")
            task(g, p, 54011)
            active_peer = slots(g)
            assert len(active_peer) == 1 and 0 not in active_peer
            before = {path for path in files.entries(g) if path.startswith((A, B))}
            report["app_a_output"] = late_failure(g, p, active_peer, dependency)
            after = {path for path in files.entries(g) if path.startswith((A, B))}
            assert before <= after and (after - before) <= {A + "/.Engacer", A + RECORD}
            assert A + RECORD in after and B + RECORD not in after
            report["peer_active_through_failure"] = True
            report["peer_loaded_late_dll"] = True
            report["app_tree_additions"] = sorted(after - before)
            if not args.expect_corrupt_error:
                select_probe(g, p, B, "late-peer-stop.exe")
                task(g, p, 54011)
                assert not slots(g)
        request = read_request(disk, dependency, generation)
        report["dependency_request"] = request
        assert {root: hashlib.sha256(ui.s.s.document(disk, root + "/product.bin")).hexdigest()
                for root in (A, B)} == product_hashes
        report["install_records_unchanged"] = product_hashes
        try:
            assert request["error"] == 126, request
        except AssertionError:
            if not args.expect_corrupt_error or request["error"] != 0:
                raise
            report["mutation_detected"] = "Live error 126 was replaced by zero in the durable record"
        else:
            assert not args.expect_corrupt_error, "The corrupted error passed the original assertion"
            with boot(work, disk, out, "cold", manifest["build_id"]) as g:
                p = ui.Pointer(g)
                front(g, p)
                product(g, p, B)
                assert not files.app(g)["notice"]
                product(g, p, A)
                assert files.app(g)["notice"] == f"Saved dependency request: {dependency} (x64 1.2.3.4)"
                desktop.c.shot(g, "saved-dependency-request")
            report["restored_only_for_a"] = True
        report["passed"] = True
    finally:
        (out / "release-acceptance.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report), flush=True)


if __name__ == "__main__":
    main()
