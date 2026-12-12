"""Exercise the native DLL loader on a disposable installed app-pair clone."""
import ctypes
import hashlib
import json
import os
from pathlib import Path
import secrets

from helper261204_isolation_qemu import (
    A, B, ROOT, StoppedDisk, build, choose_file, clone, files, front, library, task, ui,
)
from m1 import command, pinned_tools

LEAF = "/System/System32/revision-dll.dll"


def main():
    pair = json.loads((ROOT / "evidence/2612/04/release-app-pair/results.json").read_text())
    manifest = json.loads(ui.manifest_path12().read_text())
    assert pair["passed"] and pair["build_id"] == manifest["build_id"]
    source = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m2612-04-app-pair"
              / pair["fixture"] / "owned.img")
    work, disk, receipt = clone(ui, source, "m2612-05-dll")
    out = ROOT / "build/m14-native/2612-05"
    out.mkdir(parents=True, exist_ok=True)
    lib = library(["remove"])
    tools = pinned_tools()
    identities = {A: secrets.randbelow(0x7fffffff) + 1}
    identities[B] = identities[A] ^ 0x80000000
    result = dict(passed=False, build_id=manifest["build_id"], source_commit=manifest["source_commit"],
                  clone=receipt, observations=[], dlls={})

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
