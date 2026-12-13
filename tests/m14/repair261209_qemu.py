"""Verify native x64 MSI repair and neighbor isolation on freshly installed media."""
import hashlib
import json
import secrets
from contextlib import contextmanager

from dll261205_qemu import A, B, ROOT, StoppedDisk, build, choose_file, files, front, install_pair, library, task, ui
from m1 import command, pinned_tools

APP_DLL = A + "/7z.dll"
PEER_DLL = B + "/System/System32/removal-peer.dll"
APP_MARKER = "M261209_7ZIP_FORMATS_VERIFIED"
PEER_MARKER = "M261208_PEER_DLL_AND_REGISTRY_VERIFIED"
WINDOWS_EXPORTS = ("LoadLibraryW", "GetProcAddress", "FreeLibrary")


def digest(data):
    return hashlib.sha256(data).hexdigest()


def select(guest, pointer, root):
    front(guest, pointer)
    pointer.desktop(12208, True)
    entries = files.entries(guest)
    roots = sorted((path for path in (A, B) if path in entries), key=lambda path: entries[path]["index"])
    pointer.desktop(12200 + roots.index(root), True)


def run(guest, pointer, root, leaf, expectation):
    select(guest, pointer, root)
    pointer.desktop(12301, True)
    choose_file(guest, pointer, root + "/" + leaf)
    start = len(guest.log())
    try:
        output = task(guest, pointer, 54011)
    except AssertionError:
        if not isinstance(expectation, int):
            raise
        exits = [line for line in guest.log()[start:].splitlines() if "M142_ROOT_EXIT" in line]
        assert len(exits) == 1 and exits[0].endswith(f"code=0x{expectation:016x}"), exits
        return exits[0]
    assert isinstance(expectation, str) and expectation in output, output
    return output


def main():
    manifest = json.loads(ui.manifest_path12().read_text())
    iso_sha = digest(ui.iso_path12().read_bytes())
    assert manifest["artifacts"][ui.IMAGE12 + ".iso"]["sha256"] == iso_sha
    work = ui.q.new_work("m2612-09-repair")
    disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    out = ROOT / "build/m14-native/2612-09" / ui.IMAGE12
    out.mkdir(parents=True, exist_ok=True)
    identity, registry = secrets.randbits(32), secrets.randbits(32)
    result = dict(passed=False, source_commit=manifest["source_commit"], build_id=manifest["build_id"],
                  iso_sha256=iso_sha, expected_peer_export=identity, expected_peer_registry=registry,
                  probes={}, observations=[], snapshots={})
    document = ui.s.s.document

    @contextmanager
    def stopped_volume():
        volume = StoppedDisk(disk, library())
        try:
            yield volume
        finally:
            volume.close()

    @contextmanager
    def boot(phase):
        guest = ui.guest(work / phase, disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(guest)
        try:
            with guest:
                assert "M7_DESKTOP_READY build=" + manifest["build_id"] in guest.log()
                yield guest, ui.Pointer(guest)
        finally:
            (out / (phase + ".log")).write_text(guest.log(), encoding="utf-8")

    def snapshot(phase):
        hashes = {path: digest(document(disk, path, 32 * 1024 * 1024))
                  for path in (APP_DLL, PEER_DLL, A + "/product.bin", B + "/product.bin")}
        result["snapshots"][phase] = hashes
        return hashes

    def observe(phase, guest, pointer, root, leaf, expectation):
        output = run(guest, pointer, root, leaf, expectation)
        result["observations"].append(dict(phase=phase, app=root, probe=leaf, output=output))

    try:
        install_pair(work, disk, out, manifest["build_id"])
        original = document(disk, APP_DLL, 32 * 1024 * 1024)
        export = b"GetNumberOfFormats\0"
        assert original.count(export) == 1
        changed = original.replace(export, b"GetXumberOfFormats\0")
        assert changed != original

        tools = pinned_tools()
        obj, dll = work / "peer.obj", work / "peer.dll"
        command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2",
                 f"-DBUNDLE_IDENTITY={identity}u", "-c", ROOT / "tests/m14/private1410_dll.c", "-o", obj])
        command([tools["lld-link"], "/dll", "/noentry", "/nodefaultlib", "/timestamp:0",
                 "/out:" + str(dll), obj])
        app_leaf = "repair-check-a.exe"
        with stopped_volume() as volume:
            app = build(work / "app-probe", source=ROOT / "tests/m14/repair261209_probe.c",
                        kernel_exports=WINDOWS_EXPORTS).read_bytes()
            volume.put(A + "/" + app_leaf, app)
            result["probes"][app_leaf] = digest(app)
            volume.mkdir(B + "/System")
            volume.mkdir(B + "/System/System32")
            volume.put(PEER_DLL, dll.read_bytes())
            for mode in ("write", "read", "wrong"):
                value = registry ^ 1 if mode == "wrong" else registry
                flags = [f"-DEXPECT_DLL={identity}u", f"-DEXPECT_REGISTRY={value}u"]
                if mode == "write":
                    flags.append("-DWRITE_VALUE")
                probe = build(work / mode, source=ROOT / "tests/m14/remove261208_probe.c", extra_flags=flags,
                              kernel_exports=WINDOWS_EXPORTS,
                              registry_exports=("RegOpenKeyExW", "RegCloseKey")).read_bytes()
                leaf = f"repair-peer-{mode}.exe"
                volume.put(B + "/" + leaf, probe)
                result["probes"][leaf] = digest(probe)

        with boot("baseline") as (guest, pointer):
            observe("baseline", guest, pointer, A, app_leaf, APP_MARKER)
            observe("baseline", guest, pointer, B, "repair-peer-write.exe", PEER_MARKER)
            observe("baseline", guest, pointer, B, "repair-peer-read.exe", PEER_MARKER)
        baseline = snapshot("baseline")
        assert baseline[APP_DLL] == digest(original)
        with stopped_volume() as volume:
            volume.put(APP_DLL, changed)
        assert snapshot("damaged") == {**baseline, APP_DLL: digest(changed)}

        with boot("repair") as (guest, pointer):
            observe("damaged", guest, pointer, A, app_leaf, 73)
            observe("damaged", guest, pointer, B, "repair-peer-read.exe", PEER_MARKER)
            select(guest, pointer, A)
            pointer.desktop(12302, True)
            result["repair_output"] = task(guest, pointer, 12003, timeout=600)
            observe("repaired", guest, pointer, A, app_leaf, APP_MARKER)
            observe("repaired", guest, pointer, B, "repair-peer-read.exe", PEER_MARKER)
        assert snapshot("repaired") == baseline

        with boot("cold-readback") as (guest, pointer):
            observe("cold-boot", guest, pointer, A, app_leaf, APP_MARKER)
            observe("cold-boot", guest, pointer, B, "repair-peer-read.exe", PEER_MARKER)
            observe("wrong-registry", guest, pointer, B, "repair-peer-wrong.exe", 70)
        assert snapshot("cold-boot") == baseline
        result["passed"] = True
    finally:
        (out / "results.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
