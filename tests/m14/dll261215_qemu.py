"""Install the exact release ISO and exercise an app-private transitive PE import."""
import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path
import secrets
import shutil

os.environ.setdefault("ENGACER12_IMAGE", "EngacerOS-M14R261215")

from dll261205_qemu import (
    A, B, ROOT, StoppedDisk, build, choose_file, command, files, front,
    install_pair, library, pinned_tools, task, ui,
)

PRIVATE = "/System/System32/"
BRIDGE = "revision-bridge.dll"
LEAF = "revision-leaf.dll"
PROBE = "verify-chain"
MISSING = "Unsupported import: revision-leaf.dll!BundleIdentity"
POSITIVE = "M261215_TRANSITIVE_VALUE_AND_PATHS_VERIFIED"


def fixture(work, identities):
    tools = pinned_tools()
    clang, link = tools["clang"], tools["lld-link"]
    target = ROOT / "tests/m14"
    payloads = {}
    for number, (app, value) in enumerate(identities.items()):
        app_dir = work / str(number)
        app_dir.mkdir()
        obj = app_dir / "leaf.obj"
        path = app_dir / LEAF
        command([clang, "--target=x86_64-pc-windows-msvc", "-O2",
                 f"-DBUNDLE_IDENTITY={value}u", "-c", target / "private1410_dll.c", "-o", obj])
        command([link, "/dll", "/noentry", "/nodefaultlib", "/timestamp:0",
                 "/out:" + str(path), obj])
        payloads[app] = path.read_bytes()
    obj = work / "bridge.obj"
    bridge = work / BRIDGE
    command([clang, "--target=x86_64-pc-windows-msvc", "-O2",
             "-c", target / "dll261215_bridge.c", "-o", obj])
    command([link, "/dll", "/noentry", "/nodefaultlib", "/timestamp:0",
             "/out:" + str(bridge), obj, work / "0" / "revision-leaf.lib"])
    return bridge.read_bytes(), payloads


def seed(work, disk, lib, identities, bridge, leaves):
    volume = StoppedDisk(disk, lib)
    try:
        for app, value in identities.items():
            volume.mkdir(app + "/System")
            volume.mkdir(app + PRIVATE.rstrip("/"))
            volume.put(app + PRIVATE + BRIDGE, bridge)
            volume.put(app + PRIVATE + LEAF, leaves[app])
            exe = build(work / (PROBE + "-" + str(value)), source=ROOT / "tests/m14/dll261215_probe.c",
                        extra_flags=(f"-DEXPECT_VALUE={value}u",),
                        kernel_exports=("LoadLibraryW", "GetModuleHandleW", "GetProcAddress"))
            volume.put(app + "/" + PROBE + ".exe", exe.read_bytes())
    finally:
        volume.close()


def run(work, disk, out, build_id, report, phase, cases):
    guest = ui.guest(work / phase, disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
    ui.s.normal_boot(guest)
    try:
        with guest as g:
            assert "M7_DESKTOP_READY build=" + build_id in g.log()
            p = ui.Pointer(g)
            for root, name, marker in cases:
                front(g, p)
                p.desktop(12208, True)
                entries = files.entries(g)
                roots = sorted((A, B), key=lambda path: entries[path]["index"])
                p.desktop(12200 + roots.index(root), True)
                p.desktop(12301, True)
                choose_file(g, p, root + "/" + name + ".exe")
                start = len(g.log())
                if marker is None:
                    try:
                        task(g, p, 54011)
                    except AssertionError:
                        exits = [line for line in g.log()[start:].splitlines() if "M142_ROOT_EXIT" in line]
                        assert len(exits) == 1 and exits[0].endswith("code=0x0000000000000042"), exits
                        raw = ui.memory(g, ui.symbol("info8", installed=True)[0], 496 + 16384)
                        output = exits[0] + "\n" + raw[496:].split(b"\0", 1)[0].decode(errors="replace")
                    else:
                        raise AssertionError("A's unchanged probe accepted B's substituted DLL bytes")
                elif marker == MISSING:
                    try:
                        task(g, p, 54011)
                    except AssertionError as error:
                        output = str(error)
                        assert MISSING in g.log()[start:] + output, output
                        assert POSITIVE not in g.log()[start:] + output, output
                    else:
                        raise AssertionError("A's unchanged probe succeeded without its required leaf")
                else:
                    output = task(g, p, 54011)
                    assert marker in output, output
                trace = g.log()[start:] + "\n" + output
                assert "PE source path: " + root + PRIVATE + BRIDGE in trace, trace
                other = B if root == A else A
                for dll in (BRIDGE, LEAF):
                    assert "PE source path: " + other + PRIVATE + dll not in trace, trace
                leaf = "PE source path: " + root + PRIVATE + LEAF
                assert (leaf in trace) == (marker != MISSING), trace
                report["observations"].append(dict(phase=phase, app=root, probe=name, output=output))
                print(f"{phase}: observed expected result for {root}", flush=True)
    finally:
        (out / (phase + ".log")).write_text(guest.log(), encoding="utf-8")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--reuse-installed", type=Path,
                        help="Reuse an owned fixture after verifying exact ISO and installation receipts")
    args = parser.parse_args()
    manifest = json.loads(ui.manifest_path12().read_text())
    assert manifest["build_revision"] == "r261215"
    iso_sha = hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
    assert manifest["artifacts"][ui.IMAGE12 + ".iso"]["sha256"] == iso_sha
    out = ROOT / "build/m14-native/2612-15" / ui.IMAGE12
    out.mkdir(parents=True, exist_ok=True)
    work = ui.q.new_work("m2612-15-chain")
    if args.reuse_installed:
        previous = args.reuse_installed.resolve()
        assert previous.is_relative_to(work.parent.resolve()) and previous.parent == work.parent.resolve()
        disk = previous / "owned.img"
        assert disk.stat().st_size == 2 * 1024**3
        previous_report = json.loads((out / "results.json").read_text())
        assert previous_report["iso_sha256"] == iso_sha
        assert previous_report["build_id"] == manifest["build_id"]
        log = (previous / "install" / "serial.log").read_text(encoding="utf-8")
        assert "M6_INSTALL_PASS" in log and "M7_DESKTOP_READY build=" + manifest["build_id"] in log
        pair_log = (previous / "install-apps" / "serial.log").read_text(encoding="utf-8")
        assert pair_log.count("M8_JOB_DONE code=0x0000000000000000") >= 3
        preserved = previous / "failed-acceptance"
        preserved.mkdir(exist_ok=True)
        for file in ("results.json", "both-present.log", "substituted-a.log", "missing-a.log"):
            if (out / file).exists():
                shutil.copyfile(out / file, preserved / file)
    else:
        disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    report = dict(passed=False, build_id=manifest["build_id"], source_commit=manifest["source_commit"],
                  iso_sha256=iso_sha, observations=[])
    try:
        if not args.reuse_installed:
            install_pair(work, disk, out, manifest["build_id"])
        print("Exact ISO installed and both app environments created", flush=True)
        lib = library(["remove"])
        value = secrets.randbelow(0x7fffffff) + 1
        identities = {A: value, B: value ^ 0x80000000}
        bridge, leaves = fixture(work, identities)
        report["bridge_sha256"] = hashlib.sha256(bridge).hexdigest()
        report["leaf_dlls"] = {app: dict(value=identities[app], sha256=hashlib.sha256(data).hexdigest())
                               for app, data in leaves.items()}
        seed(work, disk, lib, identities, bridge, leaves)
        run(work, disk, out, manifest["build_id"], report, "both-present",
            [(A, PROBE, POSITIVE), (B, PROBE, POSITIVE)])
        volume = StoppedDisk(disk, lib)
        try:
            volume.put(A + PRIVATE + LEAF, leaves[B])
        finally:
            volume.close()
        run(work, disk, out, manifest["build_id"], report, "substituted-a", [(A, PROBE, None)])
        volume = StoppedDisk(disk, lib)
        try:
            assert lib.v6_remove(ctypes.byref(volume.volume), (A + PRIVATE + LEAF).encode()) == 0
        finally:
            volume.close()
        run(work, disk, out, manifest["build_id"], report, "missing-a",
            [(B, PROBE, POSITIVE), (A, PROBE, MISSING)])
        report["passed"] = True
    finally:
        (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
