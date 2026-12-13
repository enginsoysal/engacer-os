"""Verify that removing one installed x64 app preserves its neighbor and user data."""
import hashlib
import json
import secrets

from dll261205_qemu import A, B, ROOT, StoppedDisk, build, choose_file, files, front, install_pair, library, task, ui
from m1 import command, pinned_tools

DOCUMENT = "/Users/Owner/Documents/removal-keep.txt"
PRIVATE_DOCUMENT = B + "/removal-keep.txt"
DLL = B + "/System/System32/removal-peer.dll"
MARKER = "M261208_PEER_DLL_AND_REGISTRY_VERIFIED"


def main():
    manifest = json.loads(ui.manifest_path12().read_text())
    sha = hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
    assert manifest["artifacts"][ui.IMAGE12 + ".iso"]["sha256"] == sha
    work = ui.q.new_work("m2612-08-removal")
    disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    out = ROOT / "build/m14-native/2612-08" / ui.IMAGE12
    out.mkdir(parents=True, exist_ok=True)
    export, registry = secrets.randbits(32), secrets.randbits(32)
    result = dict(passed=False, source_commit=manifest["source_commit"], build_id=manifest["build_id"],
                  iso_sha256=sha, expected_export=export, expected_registry=registry, observations=[])
    document = ui.s.s.document

    def snapshot():
        return {name: hashlib.sha256(document(disk, name)).hexdigest()
                for name in (DOCUMENT, PRIVATE_DOCUMENT, DLL, B + "/product.bin")}

    def verify(expected):
        actual = snapshot()
        for name, digest in expected.items():
            if actual[name] != digest:
                raise ValueError(f"Unexpected digest for {name}")
        return actual

    def start(phase):
        guest = ui.guest(work / phase, disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(guest)
        return guest

    def select(guest, pointer, root):
        front(guest, pointer)
        pointer.desktop(12208, True)
        entries = files.entries(guest)
        roots = sorted((p for p in (A, B) if p + "/product.bin" in entries), key=lambda p: entries[p]["index"])
        assert root in roots, roots
        pointer.desktop(12200 + roots.index(root), True)
        return roots

    def run_peer(guest, pointer, phase, mode):
        select(guest, pointer, B)
        pointer.desktop(12301, True)
        choose_file(guest, pointer, B + f"/survival-{mode}.exe")
        start_at = len(guest.log())
        try:
            output = task(guest, pointer, 54011)
        except AssertionError:
            if mode != "wrong":
                raise
            exits = [line for line in guest.log()[start_at:].splitlines() if "M142_ROOT_EXIT" in line]
            assert len(exits) == 1 and exits[0].endswith("code=0x0000000000000046"), exits
            output = exits[0]
        else:
            assert mode != "wrong" and MARKER in output, output
        result["observations"].append(dict(phase=phase, mode=mode, output=output))

    try:
        install_pair(work, disk, out, manifest["build_id"])
        tools = pinned_tools()
        obj, dll = work / "peer.obj", work / "peer.dll"
        command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2",
                 f"-DBUNDLE_IDENTITY={export}u", "-c", ROOT / "tests/m14/private1410_dll.c", "-o", obj])
        command([tools["lld-link"], "/dll", "/noentry", "/nodefaultlib", "/timestamp:0",
                 "/out:" + str(dll), obj])
        volume = StoppedDisk(disk, library())
        try:
            volume.mkdir(B + "/System")
            volume.mkdir(B + "/System/System32")
            volume.put(DLL, dll.read_bytes())
            volume.put(DOCUMENT, b"User document " + secrets.token_hex(24).encode() + b"\n")
            volume.put(PRIVATE_DOCUMENT, b"Peer document " + secrets.token_hex(24).encode() + b"\n")
            for mode in ("write", "read", "wrong"):
                value = registry ^ 1 if mode == "wrong" else registry
                flags = [f"-DEXPECT_DLL={export}u", f"-DEXPECT_REGISTRY={value}u"]
                if mode == "write":
                    flags.append("-DWRITE_VALUE")
                probe = build(work / mode, source=ROOT / "tests/m14/remove261208_probe.c", extra_flags=flags,
                              kernel_exports=("LoadLibraryW", "GetProcAddress", "FreeLibrary"),
                              registry_exports=("RegOpenKeyExW", "RegCloseKey"))
                volume.put(B + f"/survival-{mode}.exe", probe.read_bytes())
        finally:
            volume.close()
        result["before_removal"] = before = snapshot()
        assert document(disk, A + "/product.bin", 512 * 1024)
        assert document(disk, A + "/7z.exe", 32 * 1024 * 1024)

        boot = start("remove-a")
        try:
            with boot as guest:
                assert "M7_DESKTOP_READY build=" + manifest["build_id"] in guest.log()
                pointer = ui.Pointer(guest)
                run_peer(guest, pointer, "baseline", "write")
                run_peer(guest, pointer, "baseline", "read")
                assert len(select(guest, pointer, A)) == 2
                pointer.desktop(12002, True)
                task(guest, pointer, 12003, timeout=600)
                assert not any(path == A or path.startswith(A + "/") for path in files.entries(guest))
                run_peer(guest, pointer, "after-removal", "read")
        finally:
            (out / "remove-a.log").write_text(boot.log(), encoding="utf-8")
        result["after_removal"] = verify(before)

        cold = start("cold-readback")
        try:
            with cold as guest:
                assert "M7_DESKTOP_READY build=" + manifest["build_id"] in guest.log()
                assert not any(path == A or path.startswith(A + "/") for path in files.entries(guest))
                pointer = ui.Pointer(guest)
                run_peer(guest, pointer, "cold-boot", "read")
                run_peer(guest, pointer, "cold-boot", "wrong")
        finally:
            (out / "cold-readback.log").write_text(cold.log(), encoding="utf-8")
        result["after_cold_boot"] = verify(before)
        wrong = dict(before)
        wrong[DOCUMENT] = hashlib.sha256(b"intentionally different expected bytes").hexdigest()
        try:
            verify(wrong)
        except ValueError as error:
            assert str(error) == f"Unexpected digest for {DOCUMENT}"
            result["negative_document_control"] = str(error)
        else:
            raise AssertionError("Wrong document digest unexpectedly passed")
        result["passed"] = True
    finally:
        (out / "results.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
