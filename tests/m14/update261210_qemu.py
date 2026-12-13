"""Verify native x64 MSI update and peer isolation on freshly installed media."""
import json
import re
import secrets
import struct
import subprocess
from contextlib import contextmanager
from pathlib import Path

from dll261205_qemu import desktop, install_pair
from m1 import command, pinned_tools
from repair261209_qemu import (
    A, APP_DLL, APP_MARKER, B, PEER_DLL, PEER_MARKER, ROOT, WINDOWS_EXPORTS,
    StoppedDisk, build, choose_file, digest, front, library, run, task, ui,
)

ORIGINAL_MSI = ROOT / "third_party/7zip/7z2606-x64.msi"
MARKER = b"Engacer OS native update fixture 26.07.00.0\n"
PRODUCT = "/product.bin"
CACHE = A + "/.EngacerMSI/source.msi"
APP_PROBE = "update-check-a.exe"


def mapped_fingerprint(image):
    header = struct.unpack_from("<I", image, 60)[0]
    sections = struct.unpack_from("<H", image, header + 6)[0]
    optional = header + 24
    optional_size = struct.unpack_from("<H", image, header + 20)[0]
    header_size = struct.unpack_from("<I", image, optional + 60)[0]
    ranges = [(0, header_size)]
    for index in range(sections):
        length, offset = struct.unpack_from("<II", image, optional + optional_size + index * 40 + 16)
        ranges.append((offset, length))
    fingerprint = 2166136261
    for offset, length in ranges:
        for byte in image[offset:offset + length]:
            fingerprint = ((fingerprint ^ byte) * 16777619) & 0xFFFFFFFF
    return fingerprint


def verify_mapping(output, expected):
    fingerprints = [int(value) for value in re.findall(
        r"^Mapped PE image: 7z\.dll bytes=\d+ source-fnv32=(\d+)$", output, re.MULTILINE)]
    if fingerprints != [expected]:
        raise ValueError(f"7z.dll mapped fingerprints {fingerprints}, expected {[expected]}")


def review_update(guest, pointer, path):
    front(guest, pointer)
    pointer.desktop(12013, True)
    assert desktop.c.flag(guest, "picker12") == 9
    pointer.desktop(54019, True)
    desktop.c.key(guest, "ctrl", "a")
    desktop.c.type_text(guest, "/Users/Owner/Downloads")
    desktop.c.key(guest, "ret")
    pointer.drain()
    choose_file(guest, pointer, path)
    pointer.desktop(54011, True)
    assert "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" in task(guest, pointer, 12000)


def main():
    manifest = json.loads(ui.manifest_path12().read_text())
    sha = digest(ui.iso_path12().read_bytes())
    assert manifest["artifacts"][ui.IMAGE12 + ".iso"]["sha256"] == sha
    work = ui.q.new_work("m2612-10-update")
    disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    out = ROOT / "build/m14-native/2612-10" / ui.IMAGE12
    out.mkdir(parents=True, exist_ok=True)
    identity, registry = secrets.randbits(32), secrets.randbits(32)
    result = dict(passed=False, source_commit=manifest["source_commit"], build_id=manifest["build_id"],
                  iso_sha256=sha, expected_peer_export=identity, expected_peer_registry=registry,
                  probes={}, observations=[], snapshots={})
    document = ui.s.s.document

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
        paths = (APP_DLL, PEER_DLL, A + PRODUCT, B + PRODUCT, CACHE)
        hashes = {path: digest(document(disk, path, 32 * 1024 * 1024)) for path in paths}
        result["snapshots"][phase] = hashes
        return hashes

    def observe(phase, guest, pointer, root, leaf, expectation):
        output = run(guest, pointer, root, leaf, expectation)
        result["observations"].append(dict(phase=phase, app=root, probe=leaf, output=output))
        return output

    try:
        fixture = json.loads(subprocess.check_output(
            ["pwsh", "-NoProfile", "-NonInteractive", "-File", str(Path(__file__).with_name("update1410_package.ps1")),
             "-Original", str(ORIGINAL_MSI), "-Work", str(work / "update-package"),
             "-Payload", "7z.dll", "-ChangeMappedTimestamp"]))
        package = Path(fixture["package"])
        package_bytes = package.read_bytes()
        package_path = "/Users/Owner/Downloads/" + package.name
        result["update_msi_sha256"] = digest(package_bytes)
        install_pair(work, disk, out, manifest["build_id"])
        original = document(disk, APP_DLL, 32 * 1024 * 1024)

        updated = bytearray(original)
        header = struct.unpack_from("<I", updated, 60)[0]
        updated[header + 8] ^= 1
        updated += MARKER
        assert digest(updated) == fixture["image_sha256"]
        old_mapping, new_mapping = mapped_fingerprint(original), mapped_fingerprint(updated)
        assert old_mapping != new_mapping
        result["expected_app_dll"] = dict(original_sha256=digest(original), updated_sha256=digest(updated),
                                          original_mapping=old_mapping, updated_mapping=new_mapping)
        tools = pinned_tools()
        obj, dll = work / "peer.obj", work / "peer.dll"
        command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2",
                 f"-DBUNDLE_IDENTITY={identity}u", "-c", ROOT / "tests/m14/private1410_dll.c", "-o", obj])
        command([tools["lld-link"], "/dll", "/noentry", "/nodefaultlib", "/timestamp:0",
                 "/out:" + str(dll), obj])
        volume = StoppedDisk(disk, library())
        try:
            volume.put(package_path, package_bytes)
            app = build(work / "app-probe", source=ROOT / "tests/m14/repair261209_probe.c",
                        kernel_exports=WINDOWS_EXPORTS).read_bytes()
            volume.put(A + "/" + APP_PROBE, app)
            result["probes"][APP_PROBE] = digest(app)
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
                leaf = f"update-peer-{mode}.exe"
                volume.put(B + "/" + leaf, probe)
                result["probes"][leaf] = digest(probe)
        finally:
            volume.close()

        with boot("baseline") as (guest, pointer):
            output = observe("baseline", guest, pointer, A, APP_PROBE, APP_MARKER)
            verify_mapping(output, old_mapping)
            try:
                verify_mapping(output, new_mapping)
            except ValueError as error:
                result["negative_old_mapping"] = str(error)
            else:
                raise AssertionError("Original DLL unexpectedly matched the updated mapping")
            observe("baseline", guest, pointer, B, "update-peer-write.exe", PEER_MARKER)
            observe("baseline", guest, pointer, B, "update-peer-read.exe", PEER_MARKER)

        baseline = snapshot("baseline")
        assert baseline[APP_DLL] == digest(original)
        assert baseline[CACHE] == digest(ORIGINAL_MSI.read_bytes())
        with boot("update") as (guest, pointer):
            review_update(guest, pointer, package_path)
            pointer.desktop(12303, True)
            result["update_output"] = task(guest, pointer, 12003, timeout=600)
            verify_mapping(observe("updated", guest, pointer, A, APP_PROBE, APP_MARKER), new_mapping)
            observe("updated", guest, pointer, B, "update-peer-read.exe", PEER_MARKER)
        post = snapshot("updated")
        journal = document(disk, A + PRODUCT, 512 * 1024)
        assert journal[752:784].split(b"\0", 1)[0] == b"26.07.00.0"
        assert post[A + PRODUCT] != baseline[A + PRODUCT]
        assert post == {**baseline, APP_DLL: digest(updated), CACHE: digest(package_bytes),
                        A + PRODUCT: digest(journal)}

        with boot("cold-readback") as (guest, pointer):
            verify_mapping(observe("cold-boot", guest, pointer, A, APP_PROBE, APP_MARKER), new_mapping)
            observe("cold-boot", guest, pointer, B, "update-peer-read.exe", PEER_MARKER)
            observe("wrong-registry", guest, pointer, B, "update-peer-wrong.exe", 70)
        assert snapshot("cold-boot") == post
        result["passed"] = True
    finally:
        (out / "results.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
