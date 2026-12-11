"""Exercise the native Windows Apps picker and read-only MSIX package review."""
import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import time
import uuid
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


def fixtures(work, profile_pins, framework_review):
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
    if framework_review:
        declaration = ('<PackageDependency Name="Engacer.Framework" Publisher="CN=Engacer &amp; Partners" '
                       'MinVersion="2.3.4.5"/>')
        trusted_requirement = '<PackageDependency Name="Engacer.OwnerFramework" Publisher="CN=Engacer" MinVersion="1.0.0.0"/>'
        manifest = MANIFEST.replace("</Dependencies>", trusted_requirement + declaration + "</Dependencies>")
        (source / "AppxManifest.xml").write_bytes(manifest.encode())
        framework = work / "framework-review.msix"
        subprocess.run([str(packager), "pack", "/nv", "/o", "/d", str(source),
                        "/p", str(framework)], check=True, stdout=subprocess.DEVNULL)
        packages.append(framework)
        framework_manifest = MANIFEST.replace("Engacer.NativeReview", "Engacer.Framework")
        framework_manifest = framework_manifest.replace("</Properties>", "<Framework>true</Framework></Properties>")
        (source / "AppxManifest.xml").write_bytes(framework_manifest.encode())
        framework_manifest = framework_manifest.replace('Publisher="CN=Engacer"', 'Publisher="CN=Engacer &amp; Partners"')
        framework_manifest = framework_manifest.replace('Version="1.0.0.0"', 'Version="2.3.4.5"')
        (source / "AppxManifest.xml").write_bytes(framework_manifest.encode())
        nested_requirement = '<PackageDependency Name="Engacer.Nested" Publisher="CN=Engacer" MinVersion="1.0.0.0"/>'
        candidate_manifest = framework_manifest.replace("</Dependencies>", nested_requirement + "</Dependencies>")
        (source / "AppxManifest.xml").write_bytes(candidate_manifest.encode())
        candidate = work / "Engacer.Framework.msix"
        subprocess.run([str(packager), "pack", "/nv", "/o", "/d", str(source),
                        "/p", str(candidate)], check=True, stdout=subprocess.DEVNULL)
        nested = work / "Engacer.Nested.msix"
        missing_requirement = '<PackageDependency Name="Engacer.Missing" Publisher="CN=Engacer" MinVersion="1.0.0.0"/>'
        nested_manifest = MANIFEST.replace("Engacer.NativeReview", "Engacer.Nested")
        nested_manifest = nested_manifest.replace("</Properties>", "<Framework>true</Framework></Properties>")
        nested_manifest = nested_manifest.replace(
            "</Dependencies>", declaration + missing_requirement + trusted_requirement + "</Dependencies>")
        (source / "AppxManifest.xml").write_bytes(nested_manifest.encode())
        subprocess.run([str(packager), "pack", "/nv", "/o", "/d", str(source),
                        "/p", str(nested)], check=True, stdout=subprocess.DEVNULL)
        trusted_framework = work / "Engacer.OwnerFramework.msix"
        shutil.copyfile(ROOT / "tests/m14/fixtures/msix-owner-framework-dll.msix", trusted_framework)
        dependent_framework = work / "Engacer.DependentFramework.msix"
        shutil.copyfile(ROOT / "tests/m14/fixtures/msix-dependent-framework.msix", dependent_framework)
        packages.append(dependent_framework)
        dependent_requirement = trusted_requirement.replace("Engacer.OwnerFramework", "Engacer.DependentFramework")
        resolved_manifest = MANIFEST.replace("</Dependencies>", dependent_requirement + "</Dependencies>")
        (source / "AppxManifest.xml").write_bytes(resolved_manifest.encode())
        resolved = work / "framework-resolved-review.msix"
        subprocess.run([str(packager), "pack", "/nv", "/o", "/d", str(source),
                        "/p", str(resolved)], check=True, stdout=subprocess.DEVNULL)
        packages.extend([resolved, candidate, nested, trusted_framework])
    return packages


def main():
    if not __debug__:
        raise RuntimeError("Run this scenario without Python optimization to preserve fixture operations and acceptance checks.")
    parser = argparse.ArgumentParser()
    parser.add_argument("--install", action="store_true")
    parser.add_argument("--framework-review", action="store_true")
    parser.add_argument("--framework-layout-refusal", action="store_true")
    parser.add_argument("--framework-install", action="store_true")
    parser.add_argument("--chain-recovery", action="store_true",
                        help="Verify disk-journal recovery on the isolated stage12chain image")
    parser.add_argument("--standalone-chain", action="store_true")
    parser.add_argument("--standalone-chain-repair", action="store_true")
    parser.add_argument("--standalone-chain-update", action="store_true")
    parser.add_argument("--standalone-chain-remove", action="store_true")
    parser.add_argument("--standalone-chain-space", action="store_true")
    parser.add_argument("--remove", action="store_true")
    parser.add_argument("--repair", action="store_true")
    parser.add_argument("--interrupt-install", action="store_true")
    parser.add_argument("--update", action="store_true")
    parser.add_argument("--interrupt-update", action="store_true")
    parser.add_argument("--layout-update", action="store_true")
    parser.add_argument("--bootstrap", action="store_true")
    parser.add_argument("--external-bootstrap", action="store_true")
    parser.add_argument("--low-fixed-bootstrap", action="store_true")
    parser.add_argument("--bootstrap-notepad", action="store_true")
    parser.add_argument("--image-revision", choices=("stage12", "stage12chain", "stage12verify"))
    parser.add_argument("--original-setup", type=Path)
    parser.add_argument("--original-setup-ui", action="store_true")
    parser.add_argument("--original-setup-install-probe", action="store_true")
    parser.add_argument("--original-setup-staged-probe", action="store_true")
    parser.add_argument("--original-setup-private-drive", action="store_true")
    parser.add_argument("--original-setup-receipt", action="store_true")
    parser.add_argument("--original-setup-retry", action="store_true")
    parser.add_argument("--original-setup-owner-remove", action="store_true")
    parser.add_argument("--original-setup-repair", action="store_true")
    parser.add_argument("--original-setup-update", type=Path)
    parser.add_argument("--interrupt-repair", action="store_true")
    parser.add_argument("--interrupt-remove", action="store_true")
    args = parser.parse_args()
    args.original_setup_retry |= args.original_setup_owner_remove or args.original_setup_repair
    args.original_setup_retry |= bool(args.original_setup_update)
    args.original_setup_receipt |= args.original_setup_retry
    args.original_setup_private_drive |= args.original_setup_receipt
    args.original_setup_staged_probe |= args.original_setup_private_drive
    args.original_setup_install_probe |= args.original_setup_staged_probe
    args.original_setup_ui |= args.original_setup_install_probe
    if args.original_setup_ui and not args.original_setup:
        parser.error("--original-setup-ui requires --original-setup")
    args.standalone_chain |= args.standalone_chain_repair or args.standalone_chain_update or args.standalone_chain_remove
    if args.standalone_chain_space and (args.framework_review or args.framework_layout_refusal or
                                        args.standalone_chain or args.install):
        parser.error("--standalone-chain-space runs its own disk-space refusal scenario")
    if args.framework_layout_refusal and (args.framework_review or args.standalone_chain or args.install):
        parser.error("--framework-layout-refusal runs its own read-only review")
    args.external_bootstrap |= args.bootstrap_notepad
    args.external_bootstrap |= args.low_fixed_bootstrap
    args.bootstrap |= args.external_bootstrap
    if args.framework_install and (not args.install or args.framework_review or args.bootstrap or
                                   args.original_setup or args.remove or args.repair or args.update or
                                   args.interrupt_install):
        parser.error("--framework-install requires standalone --install")
    if args.standalone_chain and (args.install or args.framework_review or args.framework_install):
        parser.error("--standalone-chain runs its own install and restart scenario")
    if args.framework_review and args.install:
        parser.error("--framework-review runs a read-only review")
    if args.original_setup and (not args.install or args.bootstrap or args.interrupt_install
                                or args.update or args.repair or args.remove):
        parser.error("--original-setup requires standalone --install")
    if (args.remove or args.repair or args.interrupt_install or args.update) and not args.install:
        parser.error("Maintenance and interruption checks require --install")
    if args.interrupt_repair and not args.repair:
        parser.error("--interrupt-repair requires --repair")
    if args.interrupt_remove and not args.remove:
        parser.error("--interrupt-remove requires --remove")
    if args.bootstrap and (not args.install or args.interrupt_install or args.remove or args.update):
        parser.error("--bootstrap requires standalone --install")
    if args.layout_update and not args.update:
        parser.error("--layout-update requires --update")
    if args.interrupt_update and not args.update:
        parser.error("--interrupt-update requires --update")
    if args.interrupt_install and (args.remove or args.repair or args.update):
        parser.error("--interrupt-install runs the recovery sequence separately")
    if args.chain_recovery and not args.framework_install:
        parser.error("--chain-recovery requires --framework-install")
    revision = args.image_revision or ("stage12chain" if args.chain_recovery else "stage12")
    stage = STAGE.with_name(revision)
    image = "EngacerOS-M14" + revision.upper()
    replay7.REPLACEMENTS += [("EngacerOS-M14STAGE7", image),
                             ("m14stage7", "m14" + revision)]
    sys.meta_path.insert(0, replay7.ReplayLoader())
    from window144_native import StoppedDisk, c, clone, f, t, task, ui
    from fixture1 import library, types

    baseline = json.loads((stage / "compact/results.json").read_bytes())
    manifest = json.loads(ui.manifest_path12().read_bytes())
    assert baseline["passed"] and baseline["build_id"] == manifest["build_id"]
    disk_image = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{revision}-compact"
                  / baseline["owned_fixture"] / "owned.img")
    work, disk, clone_proof = clone(ui, disk_image, "m1412-appx-preview")
    profile_pins = manifest["distribution"].get("msix_publishers", [])
    packages = fixtures(work, profile_pins, args.framework_review)
    refusal_packages = []
    if args.framework_layout_refusal:
        unsupported_app = PINNED_PACKAGE.with_name("msix-standalone-unsupported-framework.msix")
        unsupported_framework = work / "Engacer.UnsupportedFramework.msix"
        shutil.copyfile(PINNED_PACKAGE.with_name("msix-unsupported-framework-layout.msix"), unsupported_framework)
        refusal_packages = [unsupported_app, unsupported_framework]
        conflicting_app = PINNED_PACKAGE.with_name("msix-standalone-framework-chain.msix")
        for installed_name, fixture_name in (
            ("Engacer.DependentFramework.msix", "msix-dependent-framework-conflicting-dll.msix"),
            ("Engacer.OwnerFramework.msix", "msix-owner-framework-dll.msix"),
        ):
            candidate = work / installed_name
            shutil.copyfile(PINNED_PACKAGE.with_name(fixture_name), candidate)
            refusal_packages.append(candidate)
        refusal_packages.append(conflicting_app)
    if args.standalone_chain or args.standalone_chain_space:
        standalone = PINNED_PACKAGE.with_name("msix-standalone-framework-chain.msix")
        for installed_name, fixture_name in (
            ("Engacer.DependentFramework.msix", "msix-dependent-framework.msix"),
            ("Engacer.OwnerFramework.msix", "msix-owner-framework-dll.msix"),
        ):
            candidate = work / installed_name
            shutil.copyfile(PINNED_PACKAGE.with_name(fixture_name), candidate)
            packages.append(candidate)
        packages.append(standalone)
        if args.standalone_chain_update:
            chain_update = PINNED_PACKAGE.with_name("msix-standalone-framework-chain-update.msix")
            packages.append(chain_update)
        if args.standalone_chain_remove:
            neighbor = PINNED_PACKAGE.with_name("msix-private-desktop.msix")
            packages.append(neighbor)
    if args.install:
        assert profile_pins, "Use the MSIX test distribution profile."
        deployment = PINNED_PACKAGE.with_name(
            "msix-layout-base.msix" if args.layout_update else "msix-private-desktop.msix")
        packages.append(deployment)
    if args.update:
        upgrade = PINNED_PACKAGE.with_name(
            "msix-layout-update.msix" if args.layout_update else "msix-private-desktop-update.msix")
        packages.append(upgrade)
    hashes = {}
    volume = StoppedDisk(disk, library())
    try:
        for package in packages + refusal_packages:
            data = package.read_bytes()
            volume.put("/Users/Owner/Downloads/" + package.name, data)
            hashes[package.name] = hashlib.sha256(data).hexdigest()
        if args.standalone_chain_space:
            @types.SOURCE
            def zero_source(_context, _offset, _output, _count):
                return 0  # v6_put clears the scratch page before calling the source.

            # Leave more than any individual package needs and less than the whole chain.
            page_bytes, first_data_block, free_target = 4096, 160, 10
            footprint = {"AppxBlockMap.xml", "[Content_Types].xml", "AppxSignature.p7x",
                         "AppxMetadata/CodeIntegrity.cat"}
            package_pages = []
            for package in packages[-3:]:
                with zipfile.ZipFile(package) as archive:
                    payload = [entry for entry in archive.infolist() if entry.filename not in footprint]
                assert 1024 + (len(payload) + 1) * 312 < page_bytes  # One journal page.
                package_pages.append(1 + (package.stat().st_size + page_bytes - 1) // page_bytes +
                                     sum((max(1, entry.file_size) + page_bytes - 1) // page_bytes for entry in payload))
            assert max(package_pages) < free_target < sum(package_pages)
            for index in range(16):
                extents = sorted((entry.first, entry.first + (entry.size + page_bytes - 1) // page_bytes)
                                 for entry in volume.volume.entries if entry.size)
                used = sum(end - start for start, end in extents)
                free = volume.blocks - first_data_block - used
                if free == free_target:
                    break
                boundaries = [(0, first_data_block), *extents, (volume.blocks, volume.blocks)]
                largest_gap = max(right[0] - left[1] for left, right in zip(boundaries, boundaries[1:]))
                fill = min(free - free_target, largest_gap)
                assert fill > 0
                path = f"/Users/Owner/Documents/.MSIX-capacity-fixture-{index}"
                assert volume.lib.v6_put(ctypes.byref(volume.volume), path.encode(),
                                         fill * page_bytes, zero_source, None) == 0
            else:
                raise AssertionError("Could not leave the intended free space on the disposable disk")
    finally:
        volume.close()

    def review_package(guest, pointer, package, terminal, expected):
        pointer.desktop(12013, True)
        assert c.flag(guest, "picker12") == 9
        pointer.desktop(54019, True)
        c.key(guest, "ctrl", "a")
        c.type_text(guest, "/Users/Owner/Downloads")
        c.key(guest, "ret")
        pointer.drain()
        row = 55000 + f.entries(guest)["/Users/Owner/Downloads/" + package.name]["index"]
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


    def select_bundle(guest, pointer, root):
        pointer.desktop(12208, True)
        entries = f.entries(guest)
        roots = sorted((path for path in entries if path.startswith("/Applications/Windows/{")
                        and path.count("/") == 3), key=lambda path: entries[path]["index"])
        pointer.desktop(12200 + roots.index(root), True)
        return entries

    def stop_after(guest, pointer, message):
        controls = [control for control in f.controls(guest) if control[5] == 12003]
        assert controls, "Confirmation control is missing."
        x, y, width, height, _, _ = controls[-1]
        scale = c.flag(guest, "scale73")
        pointer.move((x + width // 2) * scale // 2, (y + height // 2) * scale // 2)
        pointer.drain()
        pointer.down(True)
        pointer.drain()
        with guest.serial.open("rb") as serial:
            serial.seek(0, os.SEEK_END)
            guest.qmp("input-send-event", {"events": [
                {"type": "btn", "data": {"down": False, "button": "left"}}]})
            marker = message.encode()
            recent = b""
            deadline = time.monotonic() + 120
            while time.monotonic() < deadline:
                recent += serial.read()
                if marker in recent:
                    guest.qmp("stop")
                    break
                if b"M8_JOB_FAILED" in recent:
                    address, _ = ui.symbol("info8", installed=True)
                    output = ui.memory(guest, address + 496, 16384).split(b"\0", 1)[0].decode(errors="replace")
                    raise AssertionError(output + "\n" + guest.log()[-1200:])
                recent = recent[-len(marker):]
                time.sleep(0.001)
            else:
                raise TimeoutError(guest.log()[-1500:])
        try:
            guest.qmp("quit")
        except (EOFError, OSError):
            pass

    def open_windows_apps(guest):
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "windows apps", 19)
        return pointer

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
        if args.framework_review:
            checks.extend([
                (packages[-3], "M8_JOB_DONE", "Reviewed x64 package: Engacer.Framework."),
                (packages[-6], "M8_JOB_DONE", "Reviewed x64 package: Engacer.NativeReview."),
            ])
        for package, terminal, expected in checks:
            review_package(guest, pointer, package, terminal, expected)
            if args.framework_review and package == packages[-3]:
                address, _ = ui.symbol("info8", installed=True)
                output = ui.memory(guest, address + 496, 16384).split(b"\0", 1)[0].decode()
                assert "MSIX framework package." in output
                assert not any(control[5] == 12001 for control in f.controls(guest))
        if args.standalone_chain_space:
            review_package(guest, pointer, standalone, "M8_JOB_DONE", "Reviewed x64 package: Engacer.StandaloneChain.")
            pointer.desktop(12001, True)
            before_confirmation = f.entries(guest)
            marker = len(guest.log())
            pointer.desktop(12003, True)
            assert "Free disk space for the reviewed packages" in f.app(guest)["notice"]
            assert "M8_CPL3_CREATED" not in guest.log()[marker:]
            after_confirmation = f.entries(guest)
            changes = {path for path in before_confirmation.keys() | after_confirmation.keys()
                       if before_confirmation.get(path) != after_confirmation.get(path)}
            assert not changes, changes
        if args.framework_layout_refusal:
            review_package(guest, pointer, unsupported_app, "M8_JOB_DONE",
                           "Reviewed x64 package: Engacer.UnsupportedChain. Signature matches the distribution's trusted publisher.")
            address, _ = ui.symbol("info8", installed=True)
            output = ui.memory(guest, address + 496, 16384).split(b"\0", 1)[0].decode()
            assert "Local candidate: trusted publisher but unsupported framework layout." in output, output
            assert "Verified framework graph SHA-256:" not in output
            assert not any(control[5] == 12001 for control in f.controls(guest))
            review_package(guest, pointer, conflicting_app, "M8_JOB_DONE",
                           "Reviewed x64 package: Engacer.StandaloneChain. Signature matches the distribution's trusted publisher.")
            output = ui.memory(guest, address + 496, 16384).split(b"\0", 1)[0].decode()
            assert "conflicting private framework dll: engacerframework.dll." in output.lower(), output
            assert "Verified framework graph SHA-256:" not in output
            assert not any(control[5] == 12001 for control in f.controls(guest))
        if args.framework_review:
            address, _ = ui.symbol("info8", installed=True)
            output = ui.memory(guest, address + 496, 16384).split(b"\0", 1)[0].decode()
            assert "MSIX framework dependency: Engacer.Framework (minimum 2.3.4.5), publisher CN=Engacer & Partners" in output
            assert "Local candidate: identity matches but publisher is not trusted." in output
            assert "MSIX framework dependency: Engacer.Nested (minimum 1.0.0.0)" in output
            assert "Local candidate: dependency cycle." in output
            assert "MSIX framework dependency: Engacer.Missing (minimum 1.0.0.0)" in output
            assert "Local candidate: missing or unreadable." in output
            assert "MSIX framework graph has unresolved requirements." in output
            assert "Local candidate: reuses the already verified framework." in output
            assert "Local candidate: identity matches and publisher is trusted." in output
            trusted_framework = packages[-1]
            rounded = lambda size: ((max(1, size) + 4095) // 4096) * 4096
            with zipfile.ZipFile(trusted_framework) as archive:
                payload_files = ("AppxManifest.xml", "framework.txt", "EngacerFramework.dll")
                expected_cost = rounded(trusted_framework.stat().st_size) + sum(
                    rounded(archive.getinfo(name).file_size) for name in payload_files)
            assert f"Verified framework payload and source cache bytes: {expected_cost}\n" in output
            assert "Verified framework graph SHA-256:" not in output
            resolved = packages[-4]
            review_package(guest, pointer, resolved, "M8_JOB_DONE", "Reviewed x64 package: Engacer.NativeReview.")
            output = ui.memory(guest, address + 496, 16384).split(b"\0", 1)[0].decode()
            graph_receipt = hashlib.sha256(
                b"Engacer OS MSIX framework graph\0"
                + hashlib.sha256(resolved.read_bytes()).digest()
                + hashlib.sha256(trusted_framework.read_bytes()).digest()
                + hashlib.sha256(packages[-5].read_bytes()).digest()).hexdigest()
            graph_order = ["Engacer.OwnerFramework", "Engacer.DependentFramework"]
            assert "Verified framework installation order:\n" + "".join(
                f"  {name}\n" for name in graph_order) in output
            assert f"Verified framework graph SHA-256: {graph_receipt}\n" in output
            assert "The framework review could not be retained" not in output
            assert {12009, 12010} <= {control[5] for control in f.controls(guest)}
            assert not any(control[5] == 12001 for control in f.controls(guest))


        if args.standalone_chain:
            review_package(guest, pointer, standalone, "M8_JOB_DONE", "Reviewed x64 package: Engacer.StandaloneChain.")
            pointer.desktop(12001, True)
            stop_after(guest, pointer, "M1412_FRAMEWORK_CHAIN_STEP")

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
    if args.framework_layout_refusal:
        report["refused_trusted_framework_with_unsupported_layout_before_confirmation"] = True
        report["refused_case_insensitive_framework_dll_collision_before_confirmation"] = True
    if args.standalone_chain_space:
        report["refused_entire_chain_for_insufficient_space_before_starting_any_installer"] = True
        report["available_bytes_before_review"] = free_target * page_bytes
        report["individual_package_bytes"] = [pages * page_bytes for pages in package_pages]
    if profile_pins:
        report["distribution_verified_enrolled_publisher"] = True
        report["same_publisher_name_with_unenrolled_certificate_reported_separately"] = True
        report["distribution_pins"] = profile_pins
    if args.standalone_chain:
        boot = ui.guest(work / "standalone-chain-cold-retry", disk, media="installed",
                        ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(boot)
        with boot as guest:
            pointer = open_windows_apps(guest)
            entries = f.entries(guest)
            registrations = [path for path in entries if path.startswith("/Applications/Windows/")
                             and path.endswith("/product.bin")]
            assert len(registrations) == 1, registrations
            root = registrations[0].removesuffix("/product.bin")
            marker_path = "/Data/Windows/InstallGenerations/" + root.rsplit("/", 1)[-1] + ".msix"
            assert marker_path in entries
            registration = ui.s.s.document(disk, root + "/product.bin", 512 * 1024)
            select_bundle(guest, pointer, root)
            pointer.desktop(12301, True)
            assert c.flag(guest, "picker12") == 0
            assert "finish installing its frameworks" in f.app(guest)["notice"]
            review_package(guest, pointer, standalone, "M8_JOB_DONE", "Reviewed x64 package: Engacer.StandaloneChain.")
            pointer.desktop(12001, True)
            task(guest, pointer, 12003, timeout=600)
            entries = f.entries(guest)
            assert marker_path not in entries
            children = [path for path in entries if path.startswith(root + "/Dependencies/")
                        and path.endswith("/product.bin")]
            assert len(children) == 2, children
            for child in children:
                owned = ui.s.s.document(disk, child, 512 * 1024)
                assert owned[920:928] == registration[920:928]
                assert owned[928:966].decode() == root.rsplit("/", 1)[-1]
        assert ui.s.s.document(disk, root + "/product.bin", 512 * 1024) == registration
        boot = ui.guest(work / "standalone-chain-cold-launch", disk, media="installed",
                        ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(boot)
        with boot as guest:
            pointer = open_windows_apps(guest)
            entries = select_bundle(guest, pointer, root)
            pointer.desktop(12301, True)
            pointer.desktop(55000 + entries[root + "/Package"]["index"], True)
            pointer.desktop(54011, True)
            pointer.desktop(55000 + entries[root + "/Package/Probe.exe"]["index"], True)
            output = task(guest, pointer, 54011)
            assert "M1412_MSIX_PRIVATE_DESKTOP_PASS" in output, output
        report.update(standalone_app_and_frameworks_share_generation=True,
                      refused_launch_of_incomplete_standalone_chain=True,
                      cold_retry_finished_standalone_chain_and_app_launched=True)
        if args.standalone_chain_repair:
            executable = root + "/Package/Probe.exe"
            expected = ui.s.s.document(disk, executable, 1024 * 1024)
            framework_records = {path: ui.s.s.document(disk, path, 512 * 1024) for path in children}
            volume = StoppedDisk(disk, library(["remove"]))
            try:
                assert volume.lib.v6_remove(__import__("ctypes").byref(volume.volume), executable.encode()) == 0
            finally:
                volume.close()
            boot = ui.guest(work / "standalone-chain-repair", disk, media="installed",
                            ready="M7_DESKTOP_READY", ram=128)
            ui.s.normal_boot(boot)
            with boot as guest:
                pointer = open_windows_apps(guest)
                select_bundle(guest, pointer, root)
                pointer.desktop(12302, True)
                task(guest, pointer, 12003, timeout=600)
            assert ui.s.s.document(disk, executable, 1024 * 1024) == expected
            assert all(ui.s.s.document(disk, path, 512 * 1024) == record
                       for path, record in framework_records.items())
            report["standalone_repair_restored_executable_and_preserved_framework_records"] = True
        if args.standalone_chain_update:
            framework_records = {path: ui.s.s.document(disk, path, 512 * 1024) for path in children}
            boot = ui.guest(work / "standalone-chain-update", disk, media="installed",
                            ready="M7_DESKTOP_READY", ram=128)
            ui.s.normal_boot(boot)
            with boot as guest:
                pointer = open_windows_apps(guest)
                review_package(guest, pointer, chain_update, "M8_JOB_DONE",
                               "Reviewed x64 package: Engacer.StandaloneChain.")
                pointer.drain()
                pointer.desktop(12303, True)
                task(guest, pointer, 12003, timeout=600)
            updated = ui.s.s.document(disk, root + "/product.bin", 512 * 1024)
            assert updated[752:760] == b"1.1.0.0\0" and updated[920:928] == registration[920:928]
            assert ui.s.s.document(disk, root + "/.EngacerMSI/source.msix", 16 * 1024 * 1024) == chain_update.read_bytes()
            assert all(ui.s.s.document(disk, path, 512 * 1024) == record
                       for path, record in framework_records.items())
            boot = ui.guest(work / "standalone-chain-cold-updated-launch", disk, media="installed",
                            ready="M7_DESKTOP_READY", ram=128)
            ui.s.normal_boot(boot)
            with boot as guest:
                pointer = open_windows_apps(guest)
                entries = select_bundle(guest, pointer, root)
                pointer.desktop(12301, True)
                pointer.desktop(55000 + entries[root + "/Package"]["index"], True)
                pointer.desktop(54011, True)
                pointer.desktop(55000 + entries[root + "/Package/Probe.exe"]["index"], True)
                assert "M1412_MSIX_PRIVATE_DESKTOP_PASS" in task(guest, pointer, 54011)
            report["standalone_update_preserved_generation_and_framework_records"] = True
            report["updated_standalone_app_launched_after_restart"] = True
        if args.standalone_chain_remove:
            modified = b"User-edited framework file retained during app removal.\n"
            dependent_root = next(path.removesuffix("/product.bin") for path in children
                                  if path.removesuffix("/product.bin") + "/Package/dependent.txt" in entries)
            volume = StoppedDisk(disk, library())
            try:
                volume.put(dependent_root + "/Package/dependent.txt", modified)
            finally:
                volume.close()
            boot = ui.guest(work / "standalone-chain-interrupted-removal", disk, media="installed",
                            ready="M7_DESKTOP_READY", ram=128)
            ui.s.normal_boot(boot)
            with boot as guest:
                pointer = open_windows_apps(guest)
                review_package(guest, pointer, neighbor, "M8_JOB_DONE", "Reviewed x64 package: Engacer.PrivateDesktop.")
                pointer.desktop(12001, True)
                task(guest, pointer, 12003, timeout=600)
                entries = select_bundle(guest, pointer, root)
                neighbor_root, = [path.removesuffix("/product.bin") for path in entries
                                  if path.startswith("/Applications/Windows/{") and path.endswith("/product.bin")
                                  and path.count("/") == 4 and path != root + "/product.bin"]
                neighbor_inventory = {path: value for path, value in entries.items() if path.startswith(neighbor_root)}
                pointer.desktop(12305, True)
                child_roots = sorted((path.removesuffix("/product.bin") for path in children),
                                     key=lambda path: entries[path]["index"])
                pointer.desktop(12200 + child_roots.index(dependent_root), True)
                before = f.entries(guest)
                pointer.desktop(12002, True)
                marker = len(guest.log())
                pointer.desktop(12003, True, settle=False)
                guest.wait("M8_JOB_FAILED code=0x0000000000000032", marker, 120)
                pointer.drain()
                assert f.entries(guest) == before
                address, _ = ui.symbol("info8", installed=True)
                message = ui.memory(guest, address + 304, 192).split(b"\0", 1)[0].decode()
                assert message.startswith("This app or another framework requires"), message
                select_bundle(guest, pointer, root)
                pointer.desktop(12002, True)
                stop_after(guest, pointer, "Removed a private framework from this MSIX app.")
            boot = ui.guest(work / "standalone-chain-resume-removal", disk, media="installed",
                            ready="M7_DESKTOP_READY", ram=128)
            ui.s.normal_boot(boot)
            with boot as guest:
                pointer = open_windows_apps(guest)
                entries = select_bundle(guest, pointer, root)
                assert root + "/product.bin" not in entries
                assert root + "/.EngacerMSI/transaction.bin" in entries
                assert sum(path in entries for path in children) == 1
                pointer.desktop(12002, True)
                task(guest, pointer, 12003, timeout=600)
                entries = f.entries(guest)
                assert not any(path == root or path.startswith(root + "/") for path in entries)
                assert {path: value for path, value in entries.items() if path.startswith(neighbor_root)} == neighbor_inventory
                recovered = [path for path in entries if path.startswith("/Users/Owner/Documents/Recovered applications/")
                             and path.endswith("-dependent.txt")]
                assert len(recovered) == 1, recovered
            assert ui.s.s.document(disk, recovered[0], 4096) == modified
            boot = ui.guest(work / "standalone-chain-neighbor-after-removal", disk, media="installed",
                            ready="M7_DESKTOP_READY", ram=128)
            ui.s.normal_boot(boot)
            with boot as guest:
                pointer = open_windows_apps(guest)
                entries = select_bundle(guest, pointer, neighbor_root)
                pointer.desktop(12301, True)
                pointer.desktop(55000 + entries[neighbor_root + "/Package"]["index"], True)
                pointer.desktop(54011, True)
                pointer.desktop(55000 + entries[neighbor_root + "/Package/Probe.exe"]["index"], True)
                assert "M1412_MSIX_PRIVATE_DESKTOP_PASS" in task(guest, pointer, 54011)
            report.update(refused_direct_removal_of_framework_required_by_desktop_app=True,
                          cold_recovery_finished_removal_of_app_and_both_private_frameworks=True,
                          preserved_modified_framework_file_during_app_removal=True,
                          neighbor_kept_its_inventory_and_worked_after_removal=True)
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
        if args.update:
            registration_path = root + "/product.bin"
            if args.layout_update:
                old_path, new_path = root + "/Package/retired.bin", root + "/Package/Assets/new.bin"
                user_path = root + "/Package/user-layout.txt"
                assert ui.s.s.document(disk, old_path, 4096) == b"old owned file"
                volume = StoppedDisk(disk, library())
                try:
                    volume.put(user_path, b"Keep user data through the MSIX update.")
                finally:
                    volume.close()
            prior = ui.s.s.document(disk, registration_path, 512 * 1024)
            assert prior[752:760] == b"1.0.0.0" + bytes(1)
            generation = struct.unpack_from("<Q", prior, 920)[0]
            assert generation
            attempts = (True, False) if args.interrupt_update else (False,)
            for interrupt in attempts:
                updating = ui.guest(work / ("interrupted-update" if interrupt else "apply-update"),
                                    disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
                ui.s.normal_boot(updating)
                with updating as guest:
                    pointer = ui.Pointer(guest)
                    pointer.drain()
                    c.key(guest, "esc")
                    t.close_all(guest, pointer)
                    t.launch(guest, pointer, "windows apps", 19)
                    review_package(guest, pointer, upgrade, "M8_JOB_DONE",
                                   "Reviewed x64 package: Engacer.PrivateDesktop.")
                    pointer.drain()
                    pointer.desktop(12303, True)
                    if interrupt:
                        marker = len(guest.log())
                        pointer.desktop(12003, True, settle=False)
                        guest.wait("Staging the verified MSIX update.", marker, 120)
                        try:
                            guest.qmp("quit")
                        except (EOFError, OSError):
                            pass
                    else:
                        task(guest, pointer, 12003, timeout=600)
                if interrupt:
                    assert ui.s.s.document(disk, registration_path, 512 * 1024) == prior
                    assert ui.s.s.document(disk, root + "/.EngacerMSI/source.msix", 16 * 1024 * 1024) == cache
                    assert ui.s.s.document(disk, root + "/Package/Probe.exe", 1024 * 1024) == native
                    if args.layout_update:
                        assert ui.s.s.document(disk, old_path, 4096) == b"old owned file"
            updated = ui.s.s.document(disk, registration_path, 512 * 1024)
            assert updated[752:760] == b"1.1.0.0" + bytes(1)
            assert struct.unpack_from("<Q", updated, 920)[0] == generation
            next_cache = ui.s.s.document(disk, root + "/.EngacerMSI/source.msix", 16 * 1024 * 1024)
            assert next_cache == upgrade.read_bytes() and next_cache != cache
            cache = next_cache
            with zipfile.ZipFile(upgrade) as archive:
                upgraded_exe = archive.read("Probe.exe")
            assert upgraded_exe != native
            assert ui.s.s.document(disk, root + "/Package/Probe.exe", 1024 * 1024) == upgraded_exe
            native = upgraded_exe
            report.update(updated_msix_and_retained_generation=True, updated_private_cache_matches=True)
            if args.layout_update:
                assert ui.s.s.document(disk, new_path, 4096) == b"new owned file"
                assert ui.s.s.document(disk, user_path, 4096) == b"Keep user data through the MSIX update."
            if args.interrupt_update:
                report["interrupted_update_kept_old_bundle_and_retried_after_restart"] = True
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
        if args.original_setup:
            setup = args.original_setup
            assert setup.is_file() and setup.suffix.lower() == ".exe", setup
            volume = StoppedDisk(disk, library())
            try:
                volume.put("/Users/Owner/Downloads/" + setup.name, setup.read_bytes())
                if args.original_setup_update:
                    replacement = args.original_setup_update
                    assert replacement.name != setup.name and replacement.is_file()
                    volume.put("/Users/Owner/Downloads/" + replacement.name, replacement.read_bytes())
                if args.original_setup_owner_remove:
                    neighbor_msi = ROOT / "third_party/7zip/7z2606-x64.msi"
                    neighbor_root = "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"
                    volume.put("/Users/Owner/Downloads/" + neighbor_msi.name, neighbor_msi.read_bytes())
            finally:
                volume.close()
        if args.bootstrap:
            definition = work / "kernel32-bootstrap.def"
            definition.write_bytes(b"LIBRARY kernel32.dll\nEXPORTS\nCreateProcessA\nGetLastError\nGetStdHandle\nWriteFile\nExitProcess\n")
            kernel32 = work / "kernel32-bootstrap.lib"
            subprocess.run(["lld-link", "/lib", "/machine:x64", "/def:" + str(definition),
                            "/out:" + str(kernel32)], check=True)
            helper = work / "Bootstrap.exe"
            placement = "/dynamicbase,/fixed:no"
            if args.external_bootstrap:
                base = "0x400000" if args.low_fixed_bootstrap else "0x111000000"
                placement = f"/base:{base},/fixed"
            subprocess.run(["clang", "--target=x86_64-pc-windows-msvc", "-fuse-ld=lld",
                            "-nostdlib", "-fno-builtin", "-Wl,/entry:entry,/subsystem:console," + placement,
                            *(["-DBOOTSTRAP_LANGUAGE1412"] if args.bootstrap_notepad else []),
                            str(Path(__file__).with_name("bootstrap_msi1412_probe.c")), str(kernel32),
                            "-o", str(helper)], check=True)
            principal = hashlib.sha256(b"/Users/Owner").hexdigest()[:32]
            msi = (Path(os.environ["LOCALAPPDATA"]) / "EngacerOS/Research/M14/0/npp.8.9.9.1.Installer.x64.msi"
                   if args.bootstrap_notepad else ROOT / "third_party/7zip/7z2606-x64.msi")
            if args.bootstrap_notepad:
                references = json.loads((ROOT / "evidence/M14/7/development/cab-host-initial.json").read_bytes())
                assert hashlib.sha256(msi.read_bytes()).hexdigest() in {
                    item["package_sha256"] for item in references["originals"]}
            package_path = root + "/.Engacer/Temp/" + principal + "/queued.msi"
            volume = StoppedDisk(disk, library())
            try:
                helper_path = ("/Users/Owner/Downloads/Bootstrap.exe" if args.external_bootstrap
                               else root + "/Package/Bootstrap.exe")
                volume.put(helper_path, helper.read_bytes())
                for leaf in ("/.Engacer", "/.Engacer/Temp", "/.Engacer/Temp/" + principal):
                    volume.mkdir(root + leaf)
                volume.put(package_path, msi.read_bytes())
            finally:
                volume.close()
        if args.interrupt_repair:
            repair = ui.guest(work / "interrupted-repair", disk, media="installed",
                              ready="M7_DESKTOP_READY", ram=128)
            ui.s.normal_boot(repair)
            with repair as guest:
                pointer = open_windows_apps(guest)
                select_bundle(guest, pointer, root)
                pointer.desktop(12302, True)
                stop_after(guest, pointer, "Staging repair from the saved MSIX package.")
            assert ui.s.s.document(disk, root + "/Package/Probe.exe", 1024 * 1024) == b"Corrupted offline"
            assert ui.s.s.document(disk, root + "/product.bin", 512 * 1024) == registration
            assert ui.s.s.document(disk, root + "/.EngacerMSI/source.msix", 16 * 1024 * 1024) == cache
        cold = ui.guest(work / "cold-launch", disk, media="installed",
                        ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(cold)
        with cold as guest:
            pointer = open_windows_apps(guest)
            entries = select_bundle(guest, pointer, root)
            if args.layout_update:
                assert old_path not in entries and new_path in entries and user_path in entries
                report.update(added_and_retired_owned_msix_files=True, preserved_untracked_bundle_file=True)
            if args.repair:
                pointer.desktop(12302, True)
                task(guest, pointer, 12003, timeout=600)
                entries = f.entries(guest)
            if args.original_setup:
                review_package(guest, pointer, setup, "M8_JOB_DONE", "Setup executable reviewed.")
                pointer.drain()
                pointer.desktop(12306, True)
                pointer.desktop(12200, True)
                if args.original_setup_ui:
                    from original_window_trace4 import views, wait_for
                    bundle_before = {path: info for path, info in f.entries(guest).items()
                                     if path == root or path.startswith(root + "/")}
                    marker = len(guest.log())
                    pointer.desktop(12003, True, settle=False)
                    guest.wait("M8_CPL3_CREATED", marker)
                    window = wait_for(guest, lambda: next((view for view in views(guest)
                                      if view["visible"] and not view["parent"] and "7-Zip" in view["title"]), None), 90)
                    report["original_setup_window_title"] = window["title"]
                    report["original_setup_scope"] = "Open and close the original graphical setup for the selected app."
                    left, top, _, _ = window["bounds"]
                    if args.original_setup_staged_probe and not args.original_setup_private_drive:
                        edit = next(view for view in views(guest) if view["parent"] == window["handle"]
                                    and view["class_name"].casefold() == "edit")
                        x, y, width, height = edit["bounds"]
                        pointer.logical(left + 1 + x + width // 2, top + 40 + y + height // 2, installed=True)
                        c.key(guest, "end")
                        for _ in edit["title"]:
                            c.key(guest, "backspace")
                        destination = r"C:\Users\Owner\AppData\Temp\OriginalSetup"
                        for char in destination:
                            if char.isupper() or char == ":":
                                c.key(guest, "shift", "semicolon" if char == ":" else char.lower())
                            else:
                                c.key(guest, "backslash" if char == "\\" else char)
                        updated = next(view for view in views(guest) if view["handle"] == edit["handle"])
                        assert updated["title"] == destination, updated
                        report["original_setup_requested_private_stage"] = destination
                    guest.qmp("stop")
                    try:
                        guest.qmp("screendump", {"filename": str(work / "original-setup-window.ppm")})
                    finally:
                        guest.qmp("cont")
                    button_text = "install" if args.original_setup_install_probe else "cancel"
                    button = next(view for view in views(guest) if view["parent"] == window["handle"]
                                  and view["title"].replace("&", "").casefold() == button_text)
                    x, y, width, height = button["bounds"]
                    pointer.logical(left + 1 + x + width // 2, top + 40 + y + height // 2, installed=True)
                    if args.original_setup_install_probe:
                        deadline = time.monotonic() + (360 if args.original_setup_staged_probe else 30)
                        while time.monotonic() < deadline:
                            log = guest.log()[marker:]
                            if "M8_JOB_DONE" in log or "M8_JOB_FAILED" in log:
                                break
                            windows = views(guest)
                            done = next((view for view in windows if view["visible"]
                                         and view["parent"] == window["handle"]
                                         and view["class_name"].casefold() == "button"
                                         and view["title"].replace("&", "").casefold() == "close"), None)
                            if args.original_setup_staged_probe and done:
                                x, y, width, height = done["bounds"]
                                pointer.logical(left + 1 + x + width // 2, top + 40 + y + height // 2, installed=True)
                                report["original_setup_closed_after_install"] = True
                                guest.wait("M142_ROOT_EXIT pid=", marker, 30)
                                continue
                            message_box = next((view for view in windows if view["visible"]
                                                and view["owner"] == window["handle"]
                                                and view["class_name"] == "#32770"), None)
                            if message_box:
                                messages = [view["title"] for view in windows if view["parent"] == message_box["handle"]
                                            and view["class_name"].casefold() == "static" and view["title"]]
                                if messages:
                                    report["original_setup_install_messages"] = messages
                                    break
                            time.sleep(.05)
                        report["original_setup_scope"] = "Observe the original Install action under the existing app-scoped setup grant."
                        report["original_setup_install_terminal"] = next((line for line in log.splitlines()
                            if "M8_JOB_DONE" in line or "M8_JOB_FAILED" in line), "setup still running")
                        report["original_setup_visible_windows_after_install"] = [view["title"] for view in views(guest) if view["visible"]]
                    else:
                        guest.wait("M8_JOB_FAILED code=0x0000000000000001", marker, 30)
                    bundle_after = {path: info for path, info in f.entries(guest).items()
                                    if path == root or path.startswith(root + "/")}
                    if args.original_setup_install_probe:
                        report["original_setup_install_changed_app_inventory"] = bundle_after != bundle_before
                    if args.original_setup_staged_probe:
                        stage = "/Drive/7-Zip/" if args.original_setup_private_drive else "/OriginalSetup/"
                        prefix = "/.Engacer/Setup/" if args.original_setup_private_drive else "/.Engacer/Temp/"
                        report["original_setup_staged_files"] = {
                            path.split(stage, 1)[1]: {"bytes": info["size"], "crc32": f"{info['crc']:08x}"}
                            for path, info in bundle_after.items()
                            if path.startswith(root + prefix) and stage in path and info["kind"] == 1}
                        if args.original_setup_private_drive:
                            assert report["original_setup_install_terminal"] == "M8_JOB_DONE code=0x0000000000000000"
                            assert {"7z.exe", "7zFM.exe", "7z.dll", "Uninstall.exe"} <= report["original_setup_staged_files"].keys()
                            report["original_setup_default_destination_redirected_to_own_private_drive"] = True
                        registry_root = root + "/.Engacer/Registry/"
                        setup_root = root + "/.Engacer/Setup/"
                        before_registry = {path: info for path, info in bundle_before.items()
                                           if path.startswith(registry_root)}
                        after_registry = {path: info for path, info in bundle_after.items()
                                          if path.startswith(registry_root)}
                        assert after_registry == before_registry
                        report["original_setup_private_registry_records"] = sum(
                            path.startswith(setup_root) and "/Registry/" in path[len(setup_root):]
                            and info["kind"] == 1 for path, info in bundle_after.items())
                        report["original_setup_preserved_installed_app_registry"] = True
                    if not args.original_setup_install_probe:
                        assert bundle_after == bundle_before
                        report["original_setup_cancel_exit_code"] = 1
                        report["original_setup_cancel_preserved_app_inventory"] = True
                    output = ui.memory(guest, ui.symbol("info8", installed=True)[0] + 496, 16384).split(b"\0", 1)[0].decode(errors="replace")
                    worker_completed = (not args.original_setup_install_probe or
                                        report["original_setup_install_terminal"] != "setup still running")
                else:
                    try:
                        output = task(guest, pointer, 12003)
                        worker_completed = True
                    except AssertionError as error:
                        if "M8_JOB_FAILED" not in guest.log().split("M8_CPL3_CREATED")[-1]:
                            raise
                        output = str(error)
                        worker_completed = False
                report.update(original_setup_name=setup.name,
                              original_setup_sha256=hashlib.sha256(setup.read_bytes()).hexdigest(),
                              original_setup_worker_completed=worker_completed,
                              original_setup_worker_output=output)
                report["passed"] = worker_completed or args.original_setup_install_probe
            elif args.external_bootstrap:
                review_package(guest, pointer, helper, "M8_JOB_DONE", "Setup executable reviewed.")
                pointer.drain()
                pointer.desktop(12306, True)
                pointer.desktop(12200, True)
                result = task(guest, pointer, 12003)
                assert "M1412_BOOTSTRAP_MSI_REQUEST_SAVED_PASS" in result, result
            else:
                pointer.desktop(12301, True)
                executable = "Bootstrap.exe" if args.bootstrap else "Probe.exe"
                row = 55000 + entries[root + "/Package/" + executable]["index"]
                # The executable chooser starts at the app root. Open the Package folder first.
                folder = 55000 + entries[root + "/Package"]["index"]
                pointer.desktop(folder, True)
                pointer.desktop(54011, True)
                pointer.desktop(row, True)
                result = task(guest, pointer, 54011)
            expected = "M1412_MSIX_PRIVATE_DESKTOP_UPDATED_PASS" if args.update else "M1412_MSIX_PRIVATE_DESKTOP_PASS"
            if args.bootstrap:
                expected = "M1412_BOOTSTRAP_MSI_REQUEST_SAVED_PASS"
            if not args.original_setup:
                assert expected in result, result
            if args.remove:
                pointer.desktop(12002, True)
                if args.interrupt_remove:
                    stop_after(guest, pointer, "Removing files recorded for this MSIX app.")
                else:
                    task(guest, pointer, 12003, timeout=600)
                    assert not any(path == root or path.startswith(root + "/") for path in f.entries(guest))
        if args.original_setup_receipt:
            registration = ui.s.s.document(disk, root + "/product.bin", 512 * 1024)
            generation_bytes = registration[920:928]
            user = b"/Users/Owner\0"
            app_id = root.rsplit("/", 1)[-1].encode() + b"\0"
            owner = hashlib.sha256(user + app_id + generation_bytes).hexdigest().encode()
            source_digest = hashlib.sha256(setup.read_bytes()).digest()
            stage_id = hashlib.sha256(owner + source_digest).hexdigest()[:32]
            stage = root + "/.Engacer/Setup/" + stage_id
            boot = ui.guest(work / "cold-setup-receipt", disk, media="installed",
                            ready="M7_DESKTOP_READY", ram=128)
            ui.s.normal_boot(boot)
            with boot as guest:
                staged_entries = f.entries(guest)
                assert stage + "/review.bin" in staged_entries
            cached_setup = ui.s.s.document(disk, stage + "/source.exe", setup.stat().st_size)
            assert hashlib.sha256(cached_setup).digest() == source_digest
            report["original_setup_cold_private_source_matches"] = True
            raw = ui.s.s.document(disk, stage + "/review.bin", 4096)
            magic, generation, drive_bytes, source, digest, files, registry = struct.unpack("<QQQ32s32sII", raw)
            assert magic == 0x3150525554455345 and generation == int.from_bytes(generation_bytes, "little")
            assert source == source_digest and files == len(report["original_setup_staged_files"])
            assert registry == report["original_setup_private_registry_records"]
            assert drive_bytes == sum(info["bytes"] for info in report["original_setup_staged_files"].values())
            observed = hashlib.sha256()
            for path, info in sorted(staged_entries.items(), key=lambda item: item[1]["index"]):
                if not any(path == directory or path.startswith(directory + "/")
                           for directory in (stage + "/Drive", stage + "/Registry")):
                    continue
                observed.update(path[len(stage):].encode() + b"\0")
                observed.update(struct.pack("<IQ", info["kind"], info["size"]))
                if info["kind"] == 1:
                    payload = ui.s.s.document(disk, path, max(4096, info["size"]))
                    observed.update(hashlib.sha256(payload).digest())
            assert observed.digest() == digest
            report["original_setup_cold_verified_staging_receipt"] = dict(
                generation=generation, stage_digest_sha256=digest.hex(), files=files, registry_records=registry)
            if args.original_setup_retry:
                retry = ui.guest(work / "cold-setup-retry", disk, media="installed",
                                 ready="M7_DESKTOP_READY", ram=128)
                ui.s.normal_boot(retry)
                with retry as guest:
                    pointer = open_windows_apps(guest)
                    review_package(guest, pointer, setup, "M8_JOB_DONE", "Setup executable reviewed.")
                    pointer.drain()
                    pointer.desktop(12306, True)
                    pointer.desktop(12200, True)
                    marker = len(guest.log())
                    pointer.desktop(12003, True, settle=False)
                    guest.wait("M8_CPL3_CREATED", marker)
                    window = wait_for(guest, lambda: next((view for view in views(guest)
                                      if view["visible"] and not view["parent"] and "7-Zip" in view["title"]), None), 90)
                    cancel = next(view for view in views(guest) if view["parent"] == window["handle"]
                                  and view["title"].replace("&", "").casefold() == "cancel")
                    left, top, _, _ = window["bounds"]
                    x, y, width, height = cancel["bounds"]
                    pointer.logical(left + 1 + x + width // 2, top + 40 + y + height // 2, installed=True)
                    guest.wait("M8_JOB_FAILED code=0x0000000000000001", marker)
                    after = f.entries(guest)
                    assert not any(path == stage + ".pending" or path.startswith(stage + ".pending/")
                                   for path in after)
                    assert {path: info for path, info in after.items() if path.startswith(stage + "/")} == {
                        path: info for path, info in staged_entries.items() if path.startswith(stage + "/")}
                assert ui.s.s.document(disk, stage + "/review.bin", 4096) == raw
                assert ui.s.s.document(disk, root + "/product.bin", 512 * 1024) == registration
                report["original_setup_cancelled_retry_preserved_published_stage"] = True
                launch = ui.guest(work / "cold-setup-launch", disk, media="installed",
                                  ready="M7_DESKTOP_READY", ram=128)
                ui.s.normal_boot(launch)
                with launch as guest:
                    pointer = open_windows_apps(guest)
                    entries = select_bundle(guest, pointer, root)
                    pointer.desktop(12301, True)
                    locations = (root + "/.Engacer", root + "/.Engacer/Setup", stage,
                                 stage + "/Drive", stage + "/Drive/7-Zip", stage + "/Drive/7-Zip/7z.exe")
                    for location in locations:
                        row = 55000 + entries[location]["index"]
                        for _ in range(128):
                            if any(control[5] == row for control in f.controls(guest)):
                                break
                            pointer.desktop(54023, True)
                        else:
                            raise AssertionError(f"Published setup location missing from the picker: {location}")
                        pointer.desktop(row, True)
                        if location != locations[-1]:
                            pointer.desktop(54011, True)
                    output = task(guest, pointer, 54011)
                    assert any(marker + 'image: 7z.exe' in output for marker in ('Mapped PE ', 'Mapped original ')) and "7-Zip" in output, output
                report["original_setup_launched_published_x64_after_cold_restart"] = True
                if args.original_setup_repair:
                    payload = stage + "/Drive/7-Zip/7z.exe"
                    verified = ui.s.s.document(disk, payload, 4 * 1024 * 1024)
                    volume = StoppedDisk(disk, library())
                    try:
                        volume.put(payload, b"Damaged installed executable")
                        volume.put("/Users/Owner/Downloads/" + setup.name, b"Unavailable original download")
                    finally:
                        volume.close()
                    repair = ui.guest(work / "cold-setup-repair", disk, media="installed",
                                      ready="M7_DESKTOP_READY", ram=128)
                    ui.s.normal_boot(repair)
                    with repair as guest:
                        pointer = open_windows_apps(guest)
                        select_bundle(guest, pointer, root)
                        pointer.desktop(12305, True)
                        marker = len(guest.log())
                        pointer.desktop(12200, True, settle=False)
                        guest.wait("M8_CPL3_CREATED", marker)
                        window = wait_for(guest, lambda: next((view for view in views(guest)
                                          if view["visible"] and not view["parent"] and "7-Zip" in view["title"]), None), 90)
                        install = next(view for view in views(guest) if view["parent"] == window["handle"]
                                       and view["title"].replace("&", "").casefold() == "install")
                        left, top, _, _ = window["bounds"]
                        x, y, width, height = install["bounds"]
                        pointer.logical(left + 1 + x + width // 2, top + 40 + y + height // 2, installed=True)
                        close = wait_for(guest, lambda: next((view for view in views(guest)
                                         if view["visible"] and view["enabled"] and view["parent"] == window["handle"]
                                         and view["title"].replace("&", "").casefold() == "close"), None), 120)
                        x, y, width, height = close["bounds"]
                        pointer.logical(left + 1 + x + width // 2, top + 40 + y + height // 2, installed=True)
                        guest.wait("M8_JOB_DONE code=0x0000000000000000", marker, 120)
                    assert ui.s.s.document(disk, payload, 4 * 1024 * 1024) == verified
                    assert ui.s.s.document(disk, root + "/product.bin", 512 * 1024) == registration
                    report["original_setup_repair_used_private_source_and_restored_payload"] = True
                if args.original_setup_update:
                    previous = ui.s.s.document(disk, stage + "/review.bin", 4096)
                    payload = stage + "/Drive/7-Zip/7z.exe"
                    before = ui.s.s.document(disk, payload, 4 * 1024 * 1024)

                    def run_update(guest, pointer):
                        select_bundle(guest, pointer, root)
                        pointer.desktop(12305, True)
                        pointer.desktop(12320, True)
                        assert c.flag(guest, "picker12") == 9
                        pointer.desktop(54019, True)
                        c.key(guest, "ctrl", "a")
                        c.type_text(guest, "/Users/Owner/Downloads")
                        c.key(guest, "ret")
                        pointer.drain()
                        pointer.desktop(55000 + f.entries(guest)["/Users/Owner/Downloads/" + replacement.name]["index"], True)
                        pointer.desktop(54011, True)
                        marker = len(guest.log())
                        pointer.desktop(12000, True, settle=False)
                        guest.wait("M8_JOB_DONE", marker, 120)
                        marker = len(guest.log())
                        pointer.desktop(12003, True, settle=False)
                        guest.wait("M8_CPL3_CREATED", marker)
                        window = wait_for(guest, lambda: next((view for view in views(guest)
                                          if view["visible"] and not view["parent"] and "7-Zip" in view["title"]), None), 90)

                        def click(view):
                            left, top, _, _ = window["bounds"]
                            x, y, width, height = view["bounds"]
                            pointer.logical(left + 1 + x + width // 2, top + 40 + y + height // 2, installed=True)

                        click(next(view for view in views(guest) if view["parent"] == window["handle"]
                                   and view["title"].replace("&", "").casefold() == "install"))
                        close = wait_for(guest, lambda: next((view for view in views(guest)
                                         if view["visible"] and view["enabled"] and view["parent"] == window["handle"]
                                         and view["title"].replace("&", "").casefold() == "close"), None), 360)
                        return marker, lambda: click(close)

                    first = ui.guest(work / "interrupt-exe-update", disk, media="installed",
                                     ready="M7_DESKTOP_READY", ram=128)
                    ui.s.normal_boot(first)
                    with first as guest:
                        pointer = open_windows_apps(guest)
                        if args.original_setup_owner_remove:
                            review_package(guest, pointer, neighbor_msi, "M8_JOB_DONE", "Read-only MSI preview complete.")
                            pointer.desktop(12001, True)
                            task(guest, pointer, 12003, timeout=600)
                            neighbor_before_update = {path: info for path, info in f.entries(guest).items()
                                                      if path == neighbor_root or path.startswith(neighbor_root + "/")}
                            assert neighbor_root + "/7z.dll" in neighbor_before_update
                        run_update(guest, pointer)
                        assert stage + ".pending/Drive/7-Zip/7z.exe" in f.entries(guest)
                        guest.qmp("stop")
                    assert ui.s.s.document(disk, stage + "/review.bin", 4096) == previous
                    assert ui.s.s.document(disk, payload, 4 * 1024 * 1024) == before
                    retry = ui.guest(work / "retry-exe-update", disk, media="installed",
                                     ready="M7_DESKTOP_READY", ram=128)
                    ui.s.normal_boot(retry)
                    with retry as guest:
                        if args.original_setup_owner_remove:
                            assert {path: info for path, info in f.entries(guest).items()
                                    if path == neighbor_root or path.startswith(neighbor_root + "/")} == neighbor_before_update
                        marker, finish = run_update(guest, open_windows_apps(guest))
                        finish()
                        guest.wait("M8_JOB_DONE code=0x0000000000000000", marker, 120)
                        entries = f.entries(guest)
                        assert not any(path == stage + ".pending" or path.startswith(stage + ".pending/")
                                       for path in entries)
                    record = ui.s.s.document(disk, stage + "/review.bin", 4096)
                    assert len(record) == len(previous) + 32 and record[-32:] == source_digest
                    new_digest = hashlib.sha256(replacement.read_bytes()).digest()
                    assert record[24:56] == new_digest
                    assert ui.s.s.document(disk, stage + "/source.exe", replacement.stat().st_size) == replacement.read_bytes()
                    assert ui.s.s.document(disk, payload, 4 * 1024 * 1024) != before
                    assert ui.s.s.document(disk, root + "/product.bin", 512 * 1024) == registration
                    report["original_setup_update_replaced_source_and_payload_after_cold_retry"] = True
                    report["original_setup_update_source_sha256"] = new_digest.hex()
                if args.original_setup_owner_remove:
                    removal = ui.guest(work / "remove-setup-owner", disk, media="installed",
                                       ready="M7_DESKTOP_READY", ram=128)
                    ui.s.normal_boot(removal)
                    with removal as guest:
                        pointer = open_windows_apps(guest)
                        if not args.original_setup_update:
                            review_package(guest, pointer, neighbor_msi, "M8_JOB_DONE", "Read-only MSI preview complete.")
                            pointer.desktop(12001, True)
                            task(guest, pointer, 12003, timeout=600)
                        entries = select_bundle(guest, pointer, root)
                        assert stage + "/review.bin" in entries
                        neighbor_entries = {path: info for path, info in entries.items()
                                            if path == neighbor_root or path.startswith(neighbor_root + "/")}
                        assert neighbor_root + "/7z.dll" in neighbor_entries
                        if args.original_setup_update:
                            assert neighbor_entries == neighbor_before_update
                            report["original_setup_update_preserved_neighbor_inventory"] = True
                        pointer.desktop(12002, True)
                        task(guest, pointer, 12003, timeout=600)
                    check = ui.guest(work / "cold-setup-owner-removal", disk, media="installed",
                                     ready="M7_DESKTOP_READY", ram=128)
                    ui.s.normal_boot(check)
                    with check as guest:
                        pointer = open_windows_apps(guest)
                        entries = select_bundle(guest, pointer, neighbor_root)
                        assert not any(path == root or path.startswith(root + "/") for path in entries)
                        assert {path: info for path, info in entries.items()
                                if path == neighbor_root or path.startswith(neighbor_root + "/")} == neighbor_entries
                        pointer.desktop(12301, True)
                        pointer.desktop(55000 + entries[neighbor_root + "/7z.exe"]["index"], True)
                        output = task(guest, pointer, 54011)
                        assert any(marker + 'image: 7z.exe' in output for marker in ('Mapped PE ', 'Mapped original ')) and "7-Zip" in output, output
                    report["original_setup_owner_removal_preserved_neighbor_and_cold_launch"] = True
        if args.interrupt_repair:
            report["interrupted_repair_preserved_installed_state_and_cold_retry_launched"] = True
        if args.interrupt_remove:
            retry = ui.guest(work / "cold-removal-retry", disk, media="installed",
                             ready="M7_DESKTOP_READY", ram=128)
            ui.s.normal_boot(retry)
            with retry as guest:
                pointer = open_windows_apps(guest)
                entries = select_bundle(guest, pointer, root)
                assert root + "/product.bin" not in entries
                assert root + "/.EngacerMSI/transaction.bin" in entries
                pointer.desktop(12002, True)
                task(guest, pointer, 12003, timeout=600)
                assert not any(path == root or path.startswith(root + "/") for path in f.entries(guest))
            report["interrupted_removal_resumed_from_ownership_journal"] = True
        report.update(installed_bundle=root, native_executable_sha256=hashlib.sha256(native).hexdigest(),
                      cold_private_cache_matches=True, launched_x64_after_cold_restart=not (args.bootstrap or args.original_setup))
    if args.framework_install:
        fixture = ROOT / "tests/m14/fixtures/msix-owner-framework-dll.msix"
        dependent = ROOT / "tests/m14/fixtures/msix-dependent-framework.msix"
        libraries = []
        for dll, exports in (("EngacerFramework", "FrameworkValue"), ("kernel32", "GetStdHandle\nWriteFile\nExitProcess")):
            definition = work / (dll + ".def")
            definition.write_text(f"LIBRARY {dll}.dll\nEXPORTS\n{exports}\n")
            library_path = work / (dll + ".lib")
            subprocess.run(["lld-link", "/lib", "/machine:x64", "/def:" + str(definition),
                            "/out:" + str(library_path)], check=True)
            libraries.append(str(library_path))
        probe = work / "FrameworkProbe.exe"
        subprocess.run(["clang", "--target=x86_64-pc-windows-msvc", "-fuse-ld=lld", "-nostdlib",
                        "-Wl,/entry:entry,/subsystem:console,/base:0x111000000,/fixed",
                        str(Path(__file__).with_name("framework1412_probe.c")), *libraries,
                        "-o", str(probe)], check=True)
        download = "/Users/Owner/Downloads/" + fixture.name
        neighbor_msi = ROOT / "third_party/7zip/7z2606-x64.msi"
        neighbor_root = "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"
        collision_msi = work / "duplicate-dll.msi"
        shutil.copyfile(neighbor_msi, collision_msi)
        editor = work / "rename-installer-file.ps1"
        editor.write_text('''param([string]$Package)
$ErrorActionPreference = 'Stop'
$installer = New-Object -ComObject WindowsInstaller.Installer
$database = $installer.OpenDatabase($Package, 1)
$sql = "UPDATE File SET FileName = 'EngacerFramework.dll' WHERE File = '_7z.dll'"
$view = $database.OpenView($sql)
$view.Execute()
$view.Close()
$database.Commit()
''')
        subprocess.run(["powershell", "-NoProfile", "-File", str(editor), str(collision_msi)], check=True)
        volume = StoppedDisk(disk, library())
        try:
            volume.put(download, fixture.read_bytes())
            volume.put("/Users/Owner/Downloads/" + dependent.name, dependent.read_bytes())
            volume.put("/Users/Owner/Downloads/" + neighbor_msi.name, neighbor_msi.read_bytes())
            volume.put("/Users/Owner/Downloads/" + collision_msi.name, collision_msi.read_bytes())
            volume.put(root + "/Package/FrameworkProbe.exe", probe.read_bytes())
        finally:
            volume.close()
        def framework_code(name):
            digest = hashlib.sha256(
                b"Engacer OS AppX application identity\0" + name.encode() + b"\0CN=Engacer\0").digest()
            identity = bytearray(digest[:16])
            identity[6] = identity[6] & 15 | 128
            identity[8] = identity[8] & 63 | 128
            return "{" + str(uuid.UUID(bytes=bytes(identity))).upper() + "}"

        code = framework_code("Engacer.OwnerFramework")
        dependent_code = framework_code("Engacer.DependentFramework")
        child = root + "/Dependencies/" + code
        neighbor = neighbor_root + "/Dependencies/" + code
        nested = root + "/Dependencies/" + dependent_code

        def confirm_framework(guest, pointer, owner, package=fixture, name="Engacer.OwnerFramework"):
            review_package(guest, pointer, package, "M8_JOB_DONE", f"Reviewed x64 package: {name}.")
            assert not any(control[5] == 12001 for control in f.controls(guest))
            pointer.desktop(12306, True)
            entries = f.entries(guest)
            owners = sorted((path for path in (root, neighbor_root) if path + "/product.bin" in entries),
                            key=lambda path: entries[path]["index"])
            pointer.desktop(12200 + owners.index(owner), True)

        boot = ui.guest(work / "framework-install", disk, media="installed",
                        ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(boot)
        with boot as guest:
            pointer = open_windows_apps(guest)
            review_package(guest, pointer, collision_msi, "M8_JOB_DONE", "Read-only MSI preview complete.")
            pointer.desktop(12306, True)
            pointer.desktop(12200, True)
            task(guest, pointer, 12003, timeout=600)
            before_conflict = f.entries(guest)
            confirm_framework(guest, pointer, root)
            marker = len(guest.log())
            pointer.desktop(12003, True, settle=False)
            guest.wait("M8_JOB_FAILED code=0x00000000000000b7", marker, 120)
            assert f.entries(guest) == before_conflict
            select_bundle(guest, pointer, root)
            pointer.desktop(12305, True)
            pointer.desktop(12200, True)
            pointer.desktop(12002, True)
            task(guest, pointer, 12003, timeout=600)
            confirm_framework(guest, pointer, root)
            task(guest, pointer, 12003, timeout=600)
            review_package(guest, pointer, collision_msi, "M8_JOB_DONE", "Read-only MSI preview complete.")
            pointer.desktop(12306, True)
            pointer.desktop(12200, True)
            before_conflict = f.entries(guest)
            marker = len(guest.log())
            pointer.desktop(12003, True, settle=False)
            guest.wait("M8_JOB_FAILED code=0x00000000000000b7", marker, 120)
            assert f.entries(guest) == before_conflict
            review_package(guest, pointer, neighbor_msi, "M8_JOB_DONE", "Read-only MSI preview complete.")
            pointer.desktop(12001, True)
            task(guest, pointer, 12003, timeout=600)
            confirm_framework(guest, pointer, neighbor_root, dependent, "Engacer.DependentFramework")
            before_missing = f.entries(guest)
            marker = len(guest.log())
            pointer.desktop(12003, True, settle=False)
            guest.wait("M8_JOB_FAILED code=0x0000000000000032", marker, 120)
            assert f.entries(guest) == before_missing

            confirm_framework(guest, pointer, root, dependent, "Engacer.DependentFramework")
            task(guest, pointer, 12003, timeout=600)
            assert nested + "/Package/dependent.txt" in f.entries(guest)

            def select_owned_component(path):
                entries = select_bundle(guest, pointer, root)
                components = sorted((child, nested), key=lambda item: entries[item]["index"])
                pointer.desktop(12305, True)
                pointer.desktop(12200 + components.index(path), True)

            select_owned_component(child)
            before_required = f.entries(guest)
            pointer.desktop(12002, True)
            marker = len(guest.log())
            pointer.desktop(12003, True, settle=False)
            guest.wait("M8_JOB_FAILED code=0x0000000000000032", marker, 120)
            assert f.entries(guest) == before_required
            select_owned_component(nested)
            pointer.desktop(12002, True)
            task(guest, pointer, 12003, timeout=600)

        neighbor_nested = neighbor_root + "/Dependencies/" + dependent_code
        volume = StoppedDisk(disk, library())
        try:
            volume.put("/Users/Owner/Downloads/Engacer.OwnerFramework.msix", fixture.read_bytes())
        finally:
            volume.close()
        boot = ui.guest(work / "framework-chain-interrupted", disk, media="installed",
                        ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(boot)
        with boot as guest:
            pointer = open_windows_apps(guest)
            entries = f.entries(guest)
            assert neighbor not in entries and neighbor_nested not in entries
            confirm_framework(guest, pointer, neighbor_root, dependent, "Engacer.DependentFramework")
            stop_after(guest, pointer, "M1412_FRAMEWORK_CHAIN_STEP")
        if args.chain_recovery:
            owner_code = neighbor_root.rsplit("/", 1)[-1]
            journal = "/Data/Windows/InstallGenerations/" + owner_code + ".chain"
            record = ui.s.s.document(disk, journal, 4096)
            assert record[8:12] == (2).to_bytes(4, "little")
        published_prerequisite = ui.s.s.document(disk, neighbor + "/product.bin", 512 * 1024)
        assert ui.s.s.document(disk, neighbor + "/.EngacerMSI/source.msix", 16 * 1024 * 1024) == fixture.read_bytes()
        boot = ui.guest(work / "framework-chain-cold-retry", disk, media="installed",
                        ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(boot)
        with boot as guest:
            pointer = open_windows_apps(guest)
            entries = f.entries(guest)
            if args.chain_recovery:
                assert "M1412_FRAMEWORK_RECOVERY_PASS" in guest.log()
                assert neighbor not in entries and neighbor_nested not in entries
                assert child + "/product.bin" in entries
                assert not any(path.endswith(".chain") for path in entries)
            else:
                assert neighbor + "/product.bin" in entries and neighbor_nested not in entries
            confirm_framework(guest, pointer, neighbor_root, dependent, "Engacer.DependentFramework")
            marker = len(guest.log())
            task(guest, pointer, 12003, timeout=600)
            expected_steps = 2 if args.chain_recovery else 1
            assert guest.log()[marker:].count("M1412_FRAMEWORK_CHAIN_STEP") == expected_steps
            assert neighbor_nested + "/product.bin" in f.entries(guest)
            if args.chain_recovery:
                assert not any(path.endswith(".chain") for path in f.entries(guest))
        if not args.chain_recovery:
            assert ui.s.s.document(disk, neighbor + "/product.bin", 512 * 1024) == published_prerequisite
        assert ui.s.s.document(disk, neighbor_nested + "/Package/dependent.txt", 4096) == b"MSIX framework with a private prerequisite.\n"
        assert ui.s.s.document(disk, child + "/Package/framework.txt", 4096) == b"Engacer OS private framework fixture.\n"
        assert ui.s.s.document(disk, child + "/.EngacerMSI/source.msix", 16 * 1024 * 1024) == fixture.read_bytes()
        owner_record = ui.s.s.document(disk, child + "/product.bin", 512 * 1024)
        assert owner_record[920:928] == registration[920:928]
        assert owner_record[928:966].decode() == root.rsplit("/", 1)[-1]
        def neighbor_snapshot():
            return tuple(hashlib.sha256(ui.s.s.document(disk, path, 16 * 1024 * 1024)).hexdigest()
                         for path in (neighbor_root + "/product.bin", neighbor_root + "/7z.exe",
                                      neighbor + "/product.bin", neighbor + "/Package/framework.txt",
                                      neighbor + "/Package/EngacerFramework.dll",
                                      neighbor + "/.EngacerMSI/source.msix"))

        initial_neighbor = neighbor_snapshot()
        neighbor_record = ui.s.s.document(disk, neighbor + "/product.bin", 512 * 1024)
        assert neighbor_record[928:966].decode() == neighbor_root.rsplit("/", 1)[-1]
        update = ROOT / "tests/m14/fixtures/msix-owner-framework-update.msix"
        update_download = "/Users/Owner/Downloads/" + update.name
        volume = StoppedDisk(disk, library())
        try:
            volume.put(update_download, update.read_bytes())
            volume.put(neighbor_root + "/FrameworkProbe.exe", probe.read_bytes())
        finally:
            volume.close()
        def confirm_framework_update(guest):
            pointer = open_windows_apps(guest)
            select_bundle(guest, pointer, root)
            pointer.desktop(12305, True)
            pointer.desktop(12200, True)
            review_package(guest, pointer, update, "M8_JOB_DONE", "Reviewed x64 package: Engacer.OwnerFramework.")
            pointer.desktop(12303, True)
            return pointer

        boot = ui.guest(work / "framework-update-interrupted", disk, media="installed",
                        ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(boot)
        with boot as guest:
            pointer = confirm_framework_update(guest)
            stop_after(guest, pointer, "Staging the verified MSIX update.")
        assert ui.s.s.document(disk, child + "/product.bin", 512 * 1024) == owner_record
        assert ui.s.s.document(disk, child + "/Package/framework.txt", 4096) == b"Engacer OS private framework fixture.\n"
        assert ui.s.s.document(disk, child + "/.EngacerMSI/source.msix", 16 * 1024 * 1024) == fixture.read_bytes()
        assert neighbor_snapshot() == initial_neighbor

        boot = ui.guest(work / "framework-update-cold-retry", disk, media="installed",
                        ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(boot)
        with boot as guest:
            pointer = confirm_framework_update(guest)
            task(guest, pointer, 12003, timeout=600)
        assert ui.s.s.document(disk, child + "/Package/framework.txt", 4096) == b"Engacer OS updated private framework fixture.\n"
        assert ui.s.s.document(disk, child + "/.EngacerMSI/source.msix", 16 * 1024 * 1024) == update.read_bytes()
        updated_record = ui.s.s.document(disk, child + "/product.bin", 512 * 1024)
        assert updated_record[920:966] == owner_record[920:966]
        assert updated_record != owner_record and b"1.1.0.0\0" in updated_record
        assert neighbor_snapshot() == initial_neighbor
        framework_dll = child + "/Package/EngacerFramework.dll"
        expected_dll = ui.s.s.document(disk, framework_dll, 1024 * 1024)
        volume = StoppedDisk(disk, library(["remove"]))
        try:
            assert volume.lib.v6_remove(__import__("ctypes").byref(volume.volume), framework_dll.encode()) == 0
            assert volume.lib.v6_remove(__import__("ctypes").byref(volume.volume), download.encode()) == 0
            assert volume.lib.v6_remove(__import__("ctypes").byref(volume.volume), update_download.encode()) == 0
        finally:
            volume.close()
        boot = ui.guest(work / "framework-cold-readback", disk, media="installed",
                        ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(boot)
        with boot as guest:
            assert child + "/product.bin" in f.entries(guest)
            assert "/Applications/Windows/" + code not in f.entries(guest)
            pointer = open_windows_apps(guest)
            select_bundle(guest, pointer, root)
            pointer.desktop(12305, True)
            pointer.desktop(12200, True)
            pointer.desktop(12302, True)
            task(guest, pointer, 12003, timeout=600)
            entries = select_bundle(guest, pointer, root)
            pointer.desktop(12301, True)
            pointer.desktop(55000 + entries[root + "/Package"]["index"], True)
            pointer.desktop(54011, True)
            pointer.desktop(55000 + entries[root + "/Package/FrameworkProbe.exe"]["index"], True)
            output = task(guest, pointer, 54011)
            assert "M1412_PRIVATE_FRAMEWORK_DLL_PASS" in output, output
        assert ui.s.s.document(disk, framework_dll, 1024 * 1024) == expected_dll
        assert ui.s.s.document(disk, child + "/product.bin", 512 * 1024) == updated_record
        assert neighbor_snapshot() == initial_neighbor
        boot = ui.guest(work / "framework-remove", disk, media="installed",
                        ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(boot)
        with boot as guest:
            pointer = open_windows_apps(guest)
            select_bundle(guest, pointer, root)
            before_parent_remove = f.entries(guest)
            pointer.desktop(12002, True)
            marker = len(guest.log())
            pointer.desktop(12003, True, settle=False)
            guest.wait("M8_JOB_FAILED code=0x0000000000000032", marker, 120)
            assert f.entries(guest) == before_parent_remove
            address, _ = ui.symbol("info8", installed=True)
            message = ui.memory(guest, address + 304, 192).split(b"\0", 1)[0].decode()
            assert message == "Remove this app's private dependencies before removing the app."

            select_bundle(guest, pointer, root)
            pointer.desktop(12305, True)
            pointer.desktop(12200, True)
            pointer.desktop(12002, True)
            task(guest, pointer, 12003, timeout=600)
        boot = ui.guest(work / "framework-cold-removal-check", disk, media="installed",
                        ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(boot)
        with boot as guest:
            entries = f.entries(guest)
            assert root + "/product.bin" in entries
            assert not any(path == child or path.startswith(child + "/") for path in entries)
            pointer = open_windows_apps(guest)
            entries = select_bundle(guest, pointer, neighbor_root)
            pointer.desktop(12301, True)
            pointer.desktop(55000 + entries[neighbor_root + "/FrameworkProbe.exe"]["index"], True)
            output = task(guest, pointer, 54011)
            assert "M1412_PRIVATE_FRAMEWORK_DLL_PASS" in output, output
        assert neighbor_snapshot() == initial_neighbor
        assert ui.s.s.document(disk, root + "/product.bin", 512 * 1024) == registration
        boot = ui.guest(work / "app-remove-after-framework", disk, media="installed",
                        ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(boot)
        with boot as guest:
            pointer = open_windows_apps(guest)
            select_bundle(guest, pointer, root)
            pointer.desktop(12002, True)
            task(guest, pointer, 12003, timeout=600)
        boot = ui.guest(work / "app-cold-removal-check", disk, media="installed",
                        ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(boot)
        with boot as guest:
            entries = f.entries(guest)
            assert not any(path == root or path.startswith(root + "/") for path in entries)
            pointer = open_windows_apps(guest)
            entries = select_bundle(guest, pointer, neighbor_root)
            pointer.desktop(12301, True)
            pointer.desktop(55000 + entries[neighbor_root + "/FrameworkProbe.exe"]["index"], True)
            assert "M1412_PRIVATE_FRAMEWORK_DLL_PASS" in task(guest, pointer, 54011)
        assert neighbor_snapshot() == initial_neighbor
        report.update(framework_private_install=True, framework_owner_generation_verified=True,
                      framework_dll_loaded_from_private_package_after_restart=True,
                      framework_repaired_from_private_cache_and_removed_after_restart=True,
                      framework_update_kept_owner_and_generation=True,
                      refused_parent_removal_with_installed_components_before_mutation=True,
                      removed_parent_after_component_cleanup_and_neighbor_worked_after_restart=True,
                      nested_framework_used_prerequisite_installed_for_same_owner=True,
                      confirmed_framework_chain_installed_prerequisite_before_dependent_for_neighbor=True,
                      interrupted_chain_cold_retry_reused_exact_published_prerequisite=not args.chain_recovery,
                      interrupted_chain_rolled_back_and_cold_retry_reinstalled=args.chain_recovery,
                      refused_nested_framework_when_only_another_owner_had_prerequisite=True,
                      refused_removal_of_framework_required_by_sibling=True,
                      conflicting_sibling_framework_dll_refused_before_mutation=True,
                      conflicting_sibling_msi_dll_refused_before_mutation=True,
                      interrupted_framework_update_kept_both_copies_and_cold_retry_succeeded=True,
                      independent_framework_copy_survived_other_app_maintenance=True,
                      neighbor_registration_payload_and_framework_cache_sha256=initial_neighbor,
                      framework_cached_sha256=hashlib.sha256(update.read_bytes()).hexdigest())
    if args.bootstrap:
        record_path = root + "/.Engacer/BootstrapMsi.bin"
        record = ui.s.s.document(disk, record_path, 4096)
        generation, source_size = struct.unpack_from("<QQ", record)
        assert generation == struct.unpack_from("<Q", registration, 920)[0]
        assert source_size == msi.stat().st_size and record[16:48] == hashlib.sha256(msi.read_bytes()).digest()
        assert record[48:304].split(bytes(1), 1)[0].decode() == package_path
        property_value = b"NPP_LANG=french" if args.bootstrap_notepad else b"INSTALLLEVEL=3"
        assert property_value + bytes(1) in record
        check = ui.guest(work / "cold-bootstrap-request", disk, media="installed",
                         ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(check)
        with check as guest:
            pointer = open_windows_apps(guest)
            entries = select_bundle(guest, pointer, root)
            assert record_path in entries
            assert "saved MSI request" in f.app(guest)["notice"]
            before = f.entries(guest)
            review = task(guest, pointer, 12312)
            assert "Requested MSI properties:" in review and property_value.decode() in review, review
            assert {12009, 12010} <= {control[5] for control in f.controls(guest)}
            assert f.entries(guest) == before
            pointer.desktop(12001, True)
            assert f.entries(guest) == before
            output = task(guest, pointer, 12003, timeout=600)
            child_code = ("{A23B657D-838B-4C9B-8F9D-386E50C1A76B}" if args.bootstrap_notepad
                          else "{23170F69-40C1-2702-2606-000001000000}")
            child = root + "/Dependencies/" + child_code
            after = f.entries(guest)
            assert child + "/product.bin" in after
            if args.bootstrap_notepad:
                assert child + "/notepad++.exe" in after
                assert child + "/nativeLang.xml" in after
                assert "M147_ORIGINAL_DEFERRED_BODY CopyNativeLangAction result=0 continued=0" in output, output
            else:
                assert child + "/7z.exe" in after
            assert "/Applications/Windows/" + child_code + "/product.bin" not in after
        child_journal = ui.s.s.document(disk, child + "/product.bin", 512 * 1024)
        assert struct.unpack_from("<Q", child_journal, 920)[0] == generation
        assert child_journal[928:966].decode() == root.rsplit("/", 1)[-1]
        assert ui.s.s.document(disk, child + "/.EngacerMSI/source.msi", 16 * 1024 * 1024) == msi.read_bytes()
        if args.bootstrap_notepad:
            language = ui.s.s.document(disk, child + "/nativeLang.xml", 1024 * 1024)
            assert language == ui.s.s.document(disk, child + "/localization/french.xml", 1024 * 1024)
            report.update(original_notepad_custom_action_ran=True,
                          authored_language_property=property_value.decode(),
                          private_native_language_sha256=hashlib.sha256(language).hexdigest())
        if args.external_bootstrap:
            report["reviewed_external_x64_setup_ran_for_selected_owner"] = True
        report.update(confirmed_bootstrap_msi_installed_only_for_requesting_app=True,
                      native_msiexec_request_kept_owner_and_generation=True,
                      refused_foreign_source=True, saved_request_seen_after_disk_only_restart=True)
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
    if args.framework_review:
        report["verified_framework_dependency_review_without_install"] = True
        report["identified_framework_candidate_without_standalone_install"] = True
        report["matched_local_framework_candidate_but_found_no_publisher_trust"] = True
        report["nested_msix_graph_reported_cycle_and_missing_package_without_mutation"] = True
        report["trusted_framework_counted_once_in_two_graph_paths"] = True
        report["verified_framework_payload_and_source_cache_bytes"] = expected_cost
        report["verified_complete_framework_graph_sha256"] = graph_receipt
        report["verified_framework_installation_order"] = graph_order
        report["omitted_graph_receipt_for_unresolved_dependencies"] = True
    out = stage / ("appx-standalone-chain" if args.standalone_chain else "appx-framework-install" if args.framework_install else "appx-framework-review" if args.framework_review else "bootstrap-notepad" if args.bootstrap_notepad else "original-setup" if args.original_setup else "bootstrap-request" if args.bootstrap else "appx-interrupt-maintenance" if args.interrupt_repair or args.interrupt_remove else "appx-layout-update" if args.layout_update else "appx-update" if args.update else "appx-interrupt-install" if args.interrupt_install else "appx-remove" if args.remove else "appx-repair" if args.repair else "appx-install" if args.install else "appx-preview")
    if args.framework_layout_refusal:
        out = STAGE / "appx-framework-layout-refusal"
    if args.standalone_chain_space:
        out = STAGE / "appx-framework-space-refusal"
    if args.original_setup_install_probe:
        out = STAGE / "original-setup-install-probe"
    if args.original_setup_staged_probe:
        out = STAGE / "original-setup-staged-probe"
    if args.original_setup_private_drive:
        out = STAGE / "original-setup-private-drive"
    if args.original_setup_owner_remove:
        out = STAGE / "original-setup-owner-removal"
    if args.original_setup_update:
        out = STAGE / "original-setup-update"
    out.mkdir(exist_ok=True)
    (out / "results.json").write_bytes((json.dumps(report, indent=2) + "\n").encode())
    print(json.dumps(report, indent=2), flush=True)
    if not report["passed"]:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
