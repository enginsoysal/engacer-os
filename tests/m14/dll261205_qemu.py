"""Exercise native DLL lookup on a freshly installed disposable disk."""
import ctypes
import hashlib
import json
import os
from pathlib import Path
import secrets

from helper261204_isolation_qemu import (
    A, B, ROOT, StoppedDisk, build, choose_file, files, front, library, task, ui,
)
from helper261204_baseline_qemu import desktop, wizard
from m1 import command, pinned_tools

LEAF = "/System/System32/revision-dll.dll"


def install_system(work, disk, out):
    with ui.guest(work / "install", disk, media="iso", ready="M6_WIZARD_READY",
                  ram=128, resolution=(1280, 800)) as guest:
        pointer = ui.Pointer(guest)
        pointer.drain()
        for action in (2, 50011, 2, 100, 2, 2, 2):
            wizard(guest, pointer, action)
        start = len(guest.log())
        wizard(guest, pointer, 2)
        guest.wait("M6_INSTALL_PASS", start, 300)
        start = len(guest.log())
        wizard(guest, pointer, 84)
        if "M7_DESKTOP_READY" not in guest.log():
            guest.wait("M7_DESKTOP_READY", start, 180)
        (out / "install.log").write_text(guest.log(), encoding="utf-8")

def install_pair(work, disk, out, build_id, initialize_a=None, *, include_a=True):
    install_system(work, disk, out)
    package = Path(os.environ["LOCALAPPDATA"]) / "EngacerOS/Research/M14/0/npp.8.9.9.1.Installer.x64.msi"
    download = "/Users/Owner/Downloads/" + package.name
    volume = StoppedDisk(disk, library())
    try:
        volume.put(download, package.read_bytes())
    finally:
        volume.close()
    boot = ui.guest(work / "install-apps", disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
    ui.s.normal_boot(boot)
    with boot as guest:
        assert "M7_DESKTOP_READY build=" + build_id in guest.log()
        pointer = ui.Pointer(guest)
        if include_a:
            if initialize_a is None:
                front(guest, pointer)
                pointer.desktop(12001, True)
                task(guest, pointer, 12003, timeout=600)
            else:
                initialize_a(guest, pointer)
            assert A + "/product.bin" in files.entries(guest)
        front(guest, pointer)
        pointer.desktop(12013, True)
        assert desktop.c.flag(guest, "picker12") == 9
        pointer.desktop(54019, True)
        desktop.c.key(guest, "ctrl", "a")
        desktop.c.type_text(guest, "/Users/Owner/Downloads")
        desktop.c.key(guest, "ret")
        pointer.drain()
        choose_file(guest, pointer, download)
        pointer.desktop(54011, True)
        assert "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" in task(guest, pointer, 12000)
        pointer.desktop(12001, True)
        task(guest, pointer, 12003, timeout=600)
        assert B + "/product.bin" in files.entries(guest)
        (out / "install-apps.log").write_text(guest.log(), encoding="utf-8")


def main():
    manifest = json.loads(ui.manifest_path12().read_text())
    iso_sha = hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
    assert manifest["artifacts"][ui.IMAGE12 + ".iso"]["sha256"] == iso_sha
    out = ROOT / "build/m14-native/2612-05" / ui.IMAGE12
    out.mkdir(parents=True, exist_ok=True)
    work = ui.q.new_work("m2612-05-dll")
    disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    install_pair(work, disk, out, manifest["build_id"])

    lib = library(["remove"])
    tools = pinned_tools()
    identities = {A: secrets.randbelow(0x7fffffff) + 1}
    identities[B] = identities[A] ^ 0x80000000
    result = dict(passed=False, build_id=manifest["build_id"], source_commit=manifest["source_commit"],
                  iso_sha256=iso_sha, fixture=work.name, observations=[], dlls={})

    def probe(root, name, flag):
        path = build(work / name, source=ROOT / "tests/m14/dll261205_probe.c", extra_flags=(flag,),
                     kernel_exports=("LoadLibraryW", "GetProcAddress", "FreeLibrary"))
        volume.put(root + "/" + name + ".exe", path.read_bytes())

    volume = StoppedDisk(disk, lib)
    try:
        for index, (root, value) in enumerate(identities.items()):
            obj = work / f"payload{index}.obj"
            dll = work / f"payload{index}.dll"
            command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2",
                     f"-DBUNDLE_IDENTITY={value}u", "-c", ROOT / "tests/m14/private1410_dll.c", "-o", obj])
            command([tools["lld-link"], "/dll", "/noentry", "/nodefaultlib", "/timestamp:0",
                     "/out:" + str(dll), obj])
            payload = dll.read_bytes()
            volume.mkdir(root + '/System')
            volume.mkdir(root + '/System/System32')
            volume.put(root + LEAF, payload)
            result["dlls"][root] = dict(expected_export=value, sha256=hashlib.sha256(payload).hexdigest())
            probe(root, "verify-dll", f"-DEXPECT_VALUE={value}u")
        probe(A, "wrong-dll", f"-DEXPECT_VALUE={identities[B]}u")
        probe(A, "missing-dll", "-DEXPECT_MISSING")
    finally:
        volume.close()

    def run(phase, cases):
        guest = ui.guest(work / phase, disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(guest)
        try:
            with guest as g:
                assert "M7_DESKTOP_READY build=" + manifest["build_id"] in g.log()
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
                            output = exits[0]
                        else:
                            raise AssertionError("Wrong export expectation unexpectedly passed")
                    else:
                        output = task(g, p, 54011)
                        assert marker in output, output
                    result["observations"].append(dict(app=root, probe=name, output=output))
        finally:
            (out / (phase + ".log")).write_text(guest.log(), encoding="utf-8")

    positive = "M261205_DLL_PATH_CACHE_EXPORT_VERIFIED"
    try:
        run("both-present", [(A, "verify-dll", positive), (B, "verify-dll", positive),
                             (A, "wrong-dll", None)])
        volume = StoppedDisk(disk, lib)
        try:
            assert lib.v6_remove(ctypes.byref(volume.volume), (A + LEAF).encode()) == 0
        finally:
            volume.close()
        run("missing-a", [(B, "verify-dll", positive), (A, "missing-dll", "M261205_MISSING_126")])
        result["passed"] = True
    finally:
        (out / "results.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
