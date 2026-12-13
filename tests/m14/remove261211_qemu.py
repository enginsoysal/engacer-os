"""Verify that native removal honors live handles and preserves its neighbor."""
import argparse
import hashlib
import json
import secrets
from pathlib import Path

from dll261205_qemu import A, B, ROOT, StoppedDisk, build, choose_file, files, front, install_pair, library, task, ui
from m1 import command, pinned_tools
from helper261204_baseline_qemu import desktop, wait_for_open_handles, worker_output

DOCUMENT = "/Users/Owner/Documents/removal-keep.txt"
PRIVATE_DOCUMENT = B + "/removal-keep.txt"
SAMPLE = "/Users/Owner/Documents/EngineOS-Windows.txt"
EXTRACTED = "/Users/Owner/Documents/EngineOS-Windows-Extracted/EngineOS-Windows.txt"
SEVEN_ZIP = "7z2606-x64.msi"
DLL = B + "/System/System32/removal-peer.dll"
MARKER = "M261208_PEER_DLL_AND_REGISTRY_VERIFIED"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--resume", nargs=2, type=Path, metavar=("OWNED_DISK", "RECEIPT"))
    args = parser.parse_args()
    manifest = json.loads(ui.manifest_path12().read_text())
    sha = hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
    assert manifest["artifacts"][ui.IMAGE12 + ".iso"]["sha256"] == sha
    work = ui.q.new_work("m2612-11-removal")
    disk = args.resume[0] if args.resume else ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    out = ROOT / "build/m14-native/2612-11" / ui.IMAGE12
    out.mkdir(parents=True, exist_ok=True)
    export, registry = secrets.randbits(32), secrets.randbits(32)
    result = dict(passed=False, source_commit=manifest["source_commit"], build_id=manifest["build_id"],
                  iso_sha256=sha, expected_export=export, expected_registry=registry, observations=[])
    if args.resume:
        result = json.loads(args.resume[1].read_text())
        assert not result["passed"] and result["iso_sha256"] == sha
        assert result["downloads_review"]["passed"] and result["console_archive"]["passed"]
        result["resumed_after_observer_failure"] = True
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

    def initialize_a(guest, pointer):
        front(guest, pointer)
        desktop.close_all(guest, pointer)
        desktop.launch(guest, pointer, "files", 1)
        files.visit(guest, pointer, "/Users/Owner/Downloads")
        files.double(guest, pointer, files.item(guest, pointer, SEVEN_ZIP))
        assert files.app(guest)["path"] == "/Users/Owner/Downloads/" + SEVEN_ZIP
        assert files.has(guest, 12000) and not files.has(guest, 12001)
        before_review = files.entries(guest)
        try:
            output = task(guest, pointer, 12000)
        except AssertionError as error:
            result["downloads_review"] = {"passed": False, "error": str(error), "notice": files.app(guest)["notice"]}
            front(guest, pointer)
        else:
            ready = files.has(guest, 12001)
            assert files.entries(guest) == before_review, "Review must not mutate the installed volume"
            assert "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" in output and ready, output
            result["downloads_review"] = {"passed": True, "output": output, "notice": files.app(guest)["notice"]}
        assert result["downloads_review"]["passed"], result["downloads_review"]
        pointer.desktop(12001, True)
        task(guest, pointer, 12003, timeout=600)
        front(guest, pointer)
        if all(files.has(guest, action) for action in (12006, 12007)):
            try:
                create = task(guest, pointer, 12006)
                extract = task(guest, pointer, 12007)
                result["console_archive"] = {"create": create, "extract": extract}
            except AssertionError as error:
                result["console_archive"] = {"passed": False, "error": str(error)}

    try:
        if args.resume:
            verify(result["before_removal"])
        else:
            install_pair(work, disk, out, manifest["build_id"], initialize_a=initialize_a)
            if "extract" in result.get("console_archive", {}):
                source, extracted = document(disk, SAMPLE), document(disk, EXTRACTED)
                assert source and source == extracted
                result["console_archive"].update(passed=True, extracted_sha256=hashlib.sha256(extracted).hexdigest())
            tools = pinned_tools()
            obj, dll = work / "peer.obj", work / "peer.dll"
            command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2",
                     f"-DBUNDLE_IDENTITY={export}u", "-c", ROOT / "tests/m14/private1410_dll.c", "-o", obj])
            command([tools["lld-link"], "/dll", "/noentry", "/nodefaultlib", "/timestamp:0",
                     "/out:" + str(dll), obj])
            volume = StoppedDisk(disk, library())
            try:
                probe = build(work / "live-a", extra_flags=("-DREMOVAL_HANDLE_CONTROL",),
                              registry_exports=("RegCloseKey",))
                volume.put(A + "/removal-live.exe", probe.read_bytes())
                volume.put("/Users/Owner/Documents/generation-stale-handle.bin", b"held before removal")
                result["live_probe_sha256"] = hashlib.sha256(probe.read_bytes()).hexdigest()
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
                if not args.resume:
                    run_peer(guest, pointer, "baseline", "write")
                run_peer(guest, pointer, "baseline", "read")
                assert len(select(guest, pointer, A)) == 2
                pointer.desktop(12301, True)
                choose_file(guest, pointer, A + "/removal-live.exe")
                start_at = len(guest.log())
                pointer.desktop(54011, True, settle=False)
                guest.wait("M142_CHILD_CREATED", start_at, 120)
                guest.wait("M142_ROOT_EXIT", start_at, 120)
                result["open_handles"] = wait_for_open_handles(guest, start_at)
                desktop.launch(guest, pointer, "windows apps", 19)
                if files.has(guest, 12208):
                    pointer.desktop(12208, True)
                    entries = files.entries(guest)
                    roots = sorted((A, B), key=lambda path: entries[path]["index"])
                    pointer.desktop(12200 + roots.index(A), True)
                remove_attempt = len(guest.log())
                if files.has(guest, 12002):
                    pointer.desktop(12002, True)
                    pointer.desktop(12003, True)
                    refusal = files.app(guest)["notice"]
                    assert "Close the app and stop its background services" in refusal, refusal
                else:
                    assert files.has(guest, 12008), files.current_controls(guest)
                    refusal = "Windows Apps exposes Cancel task and withholds Remove app while the child is active."
                assert "M8_CPL3_CREATED command=0x0000000000000004" not in guest.log()[remove_attempt:]
                assert A + "/product.bin" in files.entries(guest)
                assert "M142_CHILD_EXIT" not in guest.log()[start_at:]
                result["live_removal_refusal"] = refusal
                guest.wait("M142_CHILD_EXIT", start_at, 120)
                exits = [line for line in guest.log()[start_at:].splitlines() if "M142_CHILD_EXIT" in line]
                output = worker_output(guest)
                assert len(exits) == 1 and exits[0].endswith("code=0x0000000000000000"), (exits, output)
                assert "M261211_CLOSED_HANDLES_INVALID_HANDLE" in output, output
                result["closed_handles"] = {"output": output, "child_exit": exits[0]}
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
