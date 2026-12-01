"""Exercise the native Windows Apps picker and read-only MSIX package review."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import zipfile

import replay7
from appx_sign1412_fixture import sign

ROOT = Path(__file__).resolve().parents[2]
PINNED_PACKAGE = ROOT / "tests/m14/fixtures/msix-publisher-review.msix"
STAGE = ROOT / "build/m14-native/stage12"
MANIFEST = """<Package xmlns="http://schemas.microsoft.com/appx/manifest/foundation/windows10">
  <Identity Name="Engacer.NativeReview" Publisher="CN=Engacer" Version="1.0.0.0" ProcessorArchitecture="x64"/>
  <Properties><DisplayName>Native Review</DisplayName><PublisherDisplayName>Engacer</PublisherDisplayName><Logo>Logo.png</Logo></Properties>
  <Dependencies><TargetDeviceFamily Name="Windows.Desktop" MinVersion="10.0.17763.0" MaxVersionTested="10.0.22621.0"/></Dependencies>
</Package>"""


def fixtures(work, profile_pins):
    sdk = Path(os.environ["ProgramFiles(x86)"]) / "Windows Kits/10/bin"
    packager = sorted(sdk.glob("*/x64/makeappx.exe"))[-1]
    source = work / "package"
    source.mkdir(exist_ok=True)
    (source / "AppxManifest.xml").write_bytes(MANIFEST.encode())
    (source / "data.bin").write_bytes(b"Engacer OS native review fixture.\r\n" * 2048)
    original, damaged = work / "review.msix", work / "changed.appx"
    subprocess.run([str(packager), "pack", "/nv", "/o", "/d", str(source),
                    "/p", str(original)], check=True, stdout=subprocess.DEVNULL)
    with zipfile.ZipFile(original) as before, zipfile.ZipFile(damaged, "w", zipfile.ZIP_DEFLATED) as after:
        for name in before.namelist():
            data = before.read(name)
            after.writestr(name, b"X" + data[1:] if name == "data.bin" else data)
    signed = work / "signed.msix"
    shutil.copyfile(original, signed)
    sign(packager.with_name("signtool.exe"), signed)
    forged = work / "bad-signature.appx"
    with zipfile.ZipFile(signed) as archive:
        central = archive.start_dir
    altered = bytearray(signed.read_bytes())
    altered[central + 14] ^= 1
    forged.write_bytes(altered)
    packages = [original, damaged, signed, forged]
    if profile_pins:
        pinned = work / "trusted.msix"
        shutil.copyfile(PINNED_PACKAGE, pinned)
        packages.append(pinned)
    return packages


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--install", action="store_true")
    parser.add_argument("--remove", action="store_true")
    parser.add_argument("--repair", action="store_true")
    parser.add_argument("--interrupt-install", action="store_true")
    args = parser.parse_args()
    if (args.remove or args.repair or args.interrupt_install) and not args.install:
        parser.error("Maintenance and interruption checks require --install")
    if args.interrupt_install and (args.remove or args.repair):
        parser.error("--interrupt-install runs the recovery sequence separately")
    replay7.REPLACEMENTS += [("EngacerOS-M14STAGE7", "EngacerOS-M14STAGE12"),
                             ("m14stage7", "m14stage12")]
    sys.meta_path.insert(0, replay7.ReplayLoader())
    from window144_native import StoppedDisk, c, clone, f, t, task, ui
    from fixture1 import library

    baseline = json.loads((STAGE / "compact/results.json").read_bytes())
    manifest = json.loads(ui.manifest_path12().read_bytes())
    assert baseline["passed"] and baseline["build_id"] == manifest["build_id"]
    disk_image = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage12-compact"
                  / baseline["owned_fixture"] / "owned.img")
    work, disk, clone_proof = clone(ui, disk_image, "m1412-appx-preview")
    profile_pins = manifest["distribution"].get("msix_publishers", [])
    packages = fixtures(work, profile_pins)
    if args.install:
        assert profile_pins, "Use the MSIX test distribution profile."
        deployment = PINNED_PACKAGE.with_name("msix-private-desktop.msix")
        packages.append(deployment)
    hashes = {}
    volume = StoppedDisk(disk, library())
    try:
        for package in packages:
            data = package.read_bytes()
            volume.put("/Users/Owner/Downloads/" + package.name, data)
            hashes[package.name] = hashlib.sha256(data).hexdigest()
    finally:
        volume.close()

    boot = ui.guest(work / "native", disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
    ui.s.normal_boot(boot)
    with boot as guest:
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "windows apps", 19)
        original = f.entries(guest)
        checks = [
            (packages[0], "M8_JOB_DONE", "Reviewed x64 package: Engacer.NativeReview. Payload hashes match. The package is unsigned."),
            (packages[1], "M8_JOB_FAILED", "MSIX/AppX review could not verify the x64 identity"),
            (packages[2], "M8_JOB_DONE", "Reviewed x64 package: Engacer.NativeReview. Signature and payload match. Publisher trust is pending."),
            (packages[3], "M8_JOB_FAILED", "MSIX/AppX review could not verify the publisher signature."),
        ]
        if profile_pins:
            checks.append((packages[4], "M8_JOB_DONE",
                           "Reviewed x64 package: Engacer.NativeReview. Signature matches the distribution's trusted publisher."))
        if args.install:
            checks.append((deployment, "M8_JOB_DONE", "Reviewed x64 package: Engacer.PrivateDesktop."))
        for package, terminal, expected in checks:
            pointer.desktop(12013, True)
            assert c.flag(guest, "picker12") == 9
            pointer.desktop(54019, True)
            c.key(guest, "ctrl", "a")
            c.type_text(guest, "/Users/Owner/Downloads")
            c.key(guest, "ret")
            pointer.drain()
            row = 55000 + original["/Users/Owner/Downloads/" + package.name]["index"]
            for _ in range(128):
                if any(control[5] == row for control in f.controls(guest)):
                    pointer.desktop(row, True)
                    pointer.desktop(54011, True)
                    break
                pointer.desktop(54023, True)
            else:
                raise AssertionError(f"Package missing from picker: {package.name}")
            before_review = f.entries(guest)
            marker = len(guest.log())
            pointer.desktop(12000, True, settle=False)
            guest.wait(terminal, marker, 120)
            address, _ = ui.symbol("info8", installed=True)
            message = ui.memory(guest, address + 304, 192).split(b"\0", 1)[0].decode()
            assert message.startswith(expected), message
            after_review = f.entries(guest)
            changed = {path for path in before_review.keys() | after_review.keys()
                       if before_review.get(path) != after_review.get(path)}
            assert not changed, changed

        if args.install:
            pointer.drain()
            pointer.desktop(12001, True)
            if args.interrupt_install:
                marker = len(guest.log())
                pointer.desktop(12003, True, settle=False)
                guest.wait("MSIX recovery record saved. Staging private package files.", marker, 120)
                try:
                    guest.qmp("quit")
                except (EOFError, OSError):
                    pass
            else:
                successful = task(guest, pointer, 12003, timeout=600)
                installed = f.entries(guest)
                registrations = [path for path in installed.keys() - original.keys()
                                 if path.startswith("/Applications/Windows/{") and path.endswith("/product.bin")]
                assert len(registrations) == 1, (successful, registrations)
                root = registrations[0].removesuffix("/product.bin")
                assert root + "/Package/Probe.exe" in installed
                assert root + "/.EngacerMSI/source.msix" in installed

    report = dict(passed=True, build_id=manifest["build_id"], source_commit=manifest["source_commit"],
                  iso_sha256=baseline["iso_sha256"], clone=clone_proof, fixture_sha256=hashes,
                  picker_reviewed_makeappx_package=True, refused_changed_payload=True,
                  review_kept_disk_entries=True, unsigned_reported=True,
                  signtool_signature_verified=True, refused_changed_signed_directory=True)
    if profile_pins:
        report["distribution_verified_enrolled_publisher"] = True
        report["same_publisher_name_with_unenrolled_certificate_reported_separately"] = True
        report["distribution_pins"] = profile_pins
    if args.interrupt_install:
        recovery = ui.guest(work / "cold-interrupt-recovery", disk, media="installed",
                            ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(recovery)
        with recovery as guest:
            pointer = ui.Pointer(guest)
            pointer.drain()
            c.key(guest, "esc")
            t.close_all(guest, pointer)
            t.launch(guest, pointer, "windows apps", 19)
            entries = f.entries(guest)
            pending = [path for path in entries if path.startswith("/Applications/Windows/{")
                       and path.endswith("/.EngacerMSI/transaction.bin")]
            assert len(pending) == 1, pending
            root = pending[0].removesuffix("/.EngacerMSI/transaction.bin")
            assert root + "/product.bin" not in entries
            pointer.desktop(12208, True)
            roots = sorted((path for path in entries if path.startswith("/Applications/Windows/{")
                            and path.count("/") == 3), key=lambda path: entries[path]["index"])
            pointer.desktop(12200 + roots.index(root), True)
            pointer.desktop(12002, True)
            task(guest, pointer, 12003, timeout=600)
            assert not any(path == root or path.startswith(root + "/") for path in f.entries(guest))
        report.update(interrupted_after_durable_msix_journal=True,
                      cold_recovery_rolled_back_unpublished_bundle=True)
    if args.install and not args.interrupt_install:
        cache = ui.s.s.document(disk, root + "/.EngacerMSI/source.msix", 16 * 1024 * 1024)
        assert cache == deployment.read_bytes()
        with zipfile.ZipFile(deployment) as archive:
            native = archive.read("Probe.exe")
        assert ui.s.s.document(disk, root + "/Package/Probe.exe", 1024 * 1024) == native
        document_data = b"Keep these user notes when removing the MSIX app."
        registration = ui.s.s.document(disk, root + "/product.bin", 512 * 1024)
        if args.repair:
            volume = StoppedDisk(disk, library())
            try:
                volume.put(root + "/Package/Probe.exe", b"Corrupted offline")
            finally:
                volume.close()
        if args.remove:
            volume = StoppedDisk(disk, library())
            try:
                volume.put(root + "/Package/user-notes.txt", document_data)
                volume.put("/Users/Owner/Documents/unrelated-msix.txt", b"Keep this other document.")
            finally:
                volume.close()
        cold = ui.guest(work / "cold-launch", disk, media="installed",
                        ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(cold)
        with cold as guest:
            pointer = ui.Pointer(guest)
            pointer.drain()
            c.key(guest, "esc")
            t.close_all(guest, pointer)
            t.launch(guest, pointer, "windows apps", 19)
            pointer.desktop(12208, True)
            entries = f.entries(guest)
            roots = sorted((path for path in entries if path.startswith("/Applications/Windows/{")
                            and path.count("/") == 3), key=lambda path: entries[path]["index"])
            pointer.desktop(12200 + roots.index(root), True)
            if args.repair:
                pointer.desktop(12302, True)
                task(guest, pointer, 12003, timeout=600)
                entries = f.entries(guest)
            pointer.desktop(12301, True)
            row = 55000 + entries[root + "/Package/Probe.exe"]["index"]
            # The executable chooser starts at the app root. Open the Package folder first.
            folder = 55000 + entries[root + "/Package"]["index"]
            pointer.desktop(folder, True)
            pointer.desktop(54011, True)
            pointer.desktop(row, True)
            result = task(guest, pointer, 54011)
            assert "M1412_MSIX_PRIVATE_DESKTOP_PASS" in result, result
            if args.remove:
                pointer.desktop(12002, True)
                task(guest, pointer, 12003, timeout=600)
                assert not any(path == root or path.startswith(root + "/") for path in f.entries(guest))
        report.update(installed_bundle=root, native_executable_sha256=hashlib.sha256(native).hexdigest(),
                      cold_private_cache_matches=True, launched_x64_after_cold_restart=True)
    if args.repair and not args.remove:
        assert ui.s.s.document(disk, root + "/Package/Probe.exe", 1024 * 1024) == native
        assert ui.s.s.document(disk, root + "/product.bin", 512 * 1024) == registration
        assert ui.s.s.document(disk, root + "/.EngacerMSI/source.msix", 16 * 1024 * 1024) == cache
        report.update(repaired_from_private_msix_cache=True,
                      repair_kept_registration_and_cache=True)
    if args.remove:
        check = ui.guest(work / "cold-removal-check", disk, media="installed",
                         ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(check)
        with check as guest:
            entries = f.entries(guest)
            assert not any(path == root or path.startswith(root + "/") for path in entries)
            recovered = [path for path in entries if path.startswith(
                "/Users/Owner/Documents/Recovered applications/") and path.endswith("-user-notes.txt")]
            assert len(recovered) == 1, recovered
        assert ui.s.s.document(disk, recovered[0], 4096) == document_data
        assert ui.s.s.document(disk, "/Users/Owner/Documents/unrelated-msix.txt", 4096) == b"Keep this other document."
        report.update(removed_app_and_private_cache_after_restart=True,
                      recovered_untracked_user_file=True, preserved_unrelated_document=True)
    out = STAGE / ("appx-interrupt-install" if args.interrupt_install else "appx-remove" if args.remove else "appx-repair" if args.repair else "appx-install" if args.install else "appx-preview")
    out.mkdir(exist_ok=True)
    (out / "results.json").write_bytes((json.dumps(report, indent=2) + "\n").encode())
    print(json.dumps(report, indent=2), flush=True)


if __name__ == "__main__":
    main()
