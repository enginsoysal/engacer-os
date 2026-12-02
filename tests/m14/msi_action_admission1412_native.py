"""Exercise native MSI review and installation through the original file picker."""
import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path
import subprocess
import struct
import sys

import replay7

ROOT = Path(__file__).resolve().parents[2]
PRODUCT = "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"
SCRIPT = r'''
$ErrorActionPreference = 'Stop'
$ui = Join-Path $env:ENGACER_MSI_ADMISSION_FIXTURES 'ui-only.msi'
$execute = Join-Path $env:ENGACER_MSI_ADMISSION_FIXTURES 'scheduled-action.msi'
Copy-Item -LiteralPath $env:ENGACER_MSI_ADMISSION_SOURCE -Destination $ui -Force
$installer = New-Object -ComObject WindowsInstaller.Installer
function edit([string]$path, [string[]]$queries) {
    $database = $installer.OpenDatabase($path,1)
    foreach($query in $queries){
        $view = $database.OpenView($query)
        $view.Execute()
        $view.Close()
    }
    $database.Commit()
    [void][Runtime.InteropServices.Marshal]::FinalReleaseComObject($database)
}
edit $ui @(
    'CREATE TABLE `CustomAction` (`Action` CHAR(72) NOT NULL, `Type` SHORT NOT NULL, `Source` CHAR(72), `Target` CHAR(255) PRIMARY KEY `Action`)',
    'INSERT INTO `CustomAction` (`Action`,`Type`,`Source`,`Target`) VALUES (''UnusedUiAction'',65,''AbsentUIBinary'',''ValidatePath'')',
    'INSERT INTO `InstallUISequence` (`Action`,`Condition`,`Sequence`) VALUES (''UnusedUiAction'',''NOT Installed'',4201)'
)
Copy-Item -LiteralPath $ui -Destination $execute -Force
edit $execute @('INSERT INTO `InstallExecuteSequence` (`Action`,`Condition`,`Sequence`) VALUES (''UnusedUiAction'',''NOT Installed'',4201)')
'''


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--image-revision", choices=("stage12", "stage12final", "stage12private"), default="stage12")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--environment", action="store_true", help="Verify private MSI environment effects")
    mode.add_argument("--original-msi", type=Path, help="Verify an unchanged package through native review and install")
    mode.add_argument("--extended-fat", action="store_true", help="Install an MSI that uses extended FAT")
    parser.add_argument("--dependency-install", action="store_true",
                        help="Install an MSI under an explicitly chosen installed app")
    parser.add_argument("--private-x86-msi", type=Path, help="Install an original x86 MSI for the x64 control app")
    parser.add_argument("--activate-x86-fixture", action="store_true")
    parser.add_argument("--dependency-context", action="store_true",
                        help="Open app A's context menu to choose its dependency")
    parser.add_argument("--dependency-library", action="store_true",
                        help="Load an installed dependency DLL through the app-local search")
    parser.add_argument("--dependency-peer", action="store_true",
                        help="Install and activate independent copies in two apps")
    parser.add_argument("--dependency-advanced", action="store_true",
                        help="Use the standalone installer's Advanced route for app B")
    parser.add_argument("--dependency-remove", action="store_true",
                        help="Remove only app A's dependency and retest both apps")
    parser.add_argument("--dependency-repair", action="store_true",
                        help="Repair a damaged dependency from the app-private cached MSI")
    parser.add_argument("--dependency-update", action="store_true",
                        help="Update only one app's installed copy of a dependency")
    parser.add_argument("--owned-empty-folder", action="store_true")
    parser.add_argument("--check-msp-metadata", action="store_true")
    parser.add_argument("--apply-msp-replacements", action="store_true")
    parser.add_argument("--delta-msp", action="store_true")
    parser.add_argument("--interrupt-msp", action="store_true")
    parser.add_argument("--remove-patched-app", action="store_true")
    parser.add_argument("--resume-publication", action="store_true",
                        help="Cold-start the durable finalization checkpoint")
    args = parser.parse_args()
    from private1410_native import B, PACKAGE
    dependency_target = B if args.private_x86_msi else PRODUCT
    revision = args.image_revision
    stage = ROOT / "build/m14-native" / revision
    if args.delta_msp and (not args.apply_msp_replacements or args.interrupt_msp):
        parser.error("--delta-msp requires uninterrupted --apply-msp-replacements")
    if args.remove_patched_app and not args.apply_msp_replacements:
        parser.error("--remove-patched-app requires --apply-msp-replacements")
    if args.interrupt_msp and not args.apply_msp_replacements:
        parser.error("--interrupt-msp requires --apply-msp-replacements")
    if args.apply_msp_replacements and not args.check_msp_metadata:
        parser.error("--apply-msp-replacements requires --check-msp-metadata")
    if args.check_msp_metadata and not args.original_msi:
        parser.error("--check-msp-metadata requires the original 7-Zip MSI")
    if args.activate_x86_fixture and not args.private_x86_msi:
        parser.error("--activate-x86-fixture requires --private-x86-msi")
    if args.private_x86_msi:
        if args.environment or args.original_msi or args.dependency_peer or args.dependency_library:
            parser.error("--private-x86-msi requires a single original dependency")
        args.original_msi = args.private_x86_msi
        args.dependency_install = True
    if args.dependency_install and (not (args.environment or args.private_x86_msi) or args.resume_publication):
        parser.error("--dependency-install requires --environment without --resume-publication")
    if args.dependency_context and not args.dependency_install:
        parser.error("--dependency-context requires --dependency-install")
    if args.dependency_library and not args.dependency_install:
        parser.error("--dependency-library requires --dependency-install")
    if args.dependency_peer and not args.dependency_library:
        parser.error("--dependency-peer requires --dependency-library")
    if args.dependency_advanced and not args.dependency_peer:
        parser.error("--dependency-advanced requires --dependency-peer")
    if args.dependency_remove and not args.dependency_peer:
        parser.error("--dependency-remove requires --dependency-peer")
    if args.dependency_repair and not args.dependency_peer:
        parser.error("--dependency-repair requires --dependency-peer")
    if args.dependency_update and not args.dependency_peer:
        parser.error("--dependency-update requires --dependency-peer")
    if args.owned_empty_folder and (not args.environment or args.dependency_install or args.resume_publication):
        parser.error("--owned-empty-folder requires the standalone environment replay")
    if args.resume_publication and not args.environment:
        parser.error("--resume-publication requires --environment")
    replay7.REPLACEMENTS += [("EngacerOS-M14STAGE7", "EngacerOS-M14" + revision.upper()),
                             ("m14stage7", "m14" + revision)]
    sys.meta_path.insert(0, replay7.ReplayLoader())
    from window144_native import StoppedDisk, c, clone, f, t, task, ui
    from fixture1 import library

    if args.activate_x86_fixture:
        out = stage / "msi-private-x86-activation"
    elif args.dependency_peer:
        out = stage / "msi-dependency-peer"
    elif args.dependency_install:
        out = stage / "msi-dependency-install"
    elif args.extended_fat:
        out = stage / "msi-extended-fat"
    elif args.original_msi:
        out = stage / "msi-original-source"
    else:
        out = stage / ("msi-private-environment" if args.environment else "msi-action-admission")
    out.mkdir(exist_ok=True)
    if args.extended_fat:
        from msi_environment1412_fixture import build_extended_fat
        args.original_msi = build_extended_fat(out / "extended-fat.msi")
    if args.environment:
        from msi_environment1412_fixture import build, build_probe
        source_name = build(out / "private-environment.msi", dependency=args.dependency_install,
                            empty_folder=args.owned_empty_folder).name
        probe = build_probe(out, library=args.dependency_library)
        sources = {source_name: out / source_name}
        if args.dependency_peer:
            sources[PACKAGE] = Path(os.environ["LOCALAPPDATA"]) / "EngacerOS/Research/M14/0" / PACKAGE
        if args.dependency_update:
            output = subprocess.check_output(
                ["pwsh", "-NoProfile", "-NonInteractive", "-File",
                 str(Path(__file__).with_name("update1410_package.ps1")),
                 "-Original", str(out / source_name), "-Work", str(out / "updated"), "-Payload", "7z.dll"])
            upgrade = json.loads(output)
            update = Path(upgrade["package"])
            sources[update.name] = update
    elif args.original_msi:
        if args.activate_x86_fixture:
            from x86_build1410 import build as build_x86
            helper_files = build_x86(private_msi=True)
            package = subprocess.check_output(
                ["pwsh", "-NoProfile", "-NonInteractive", "-File",
                 str(Path(__file__).with_name("update1410_package.ps1")),
                 "-Original", str(args.original_msi), "-Work", str(out / "helper-package"),
                 "-Replacement", str(helper_files / "helper32.exe")])
            args.original_msi = Path(json.loads(package)["package"])
        source_name = args.original_msi.name
        sources = {source_name: args.original_msi}
        if args.private_x86_msi:
            sources[PACKAGE] = Path(os.environ["LOCALAPPDATA"]) / "EngacerOS/Research/M14/0" / PACKAGE
        if args.check_msp_metadata:
            from msp_metadata1412_fixture import CABINET_CONTENTS, INTERRUPT_CONTENTS, PRODUCT as PATCH_PRODUCT, make, windows_delta
            contents = INTERRUPT_CONTENTS if args.interrupt_msp else CABINET_CONTENTS
            delta = None
            if args.delta_msp:
                contents, delta = windows_delta(args.original_msi)
            for name, code in (
                ("engacer-m1412-matching.msp", PATCH_PRODUCT),
                ("engacer-m1412-unrelated.msp", "{12345678-0000-0000-0000-123456789012}"),
            ):
                sources[name] = out / name
                make(sources[name], code, contents, delta)
    else:
        source = ROOT / "third_party/7zip/7z2606-x64.msi"
        subprocess.run(["pwsh", "-NoProfile", "-NonInteractive", "-Command", SCRIPT], check=True,
                       env=dict(os.environ, ENGACER_MSI_ADMISSION_FIXTURES=str(out),
                                ENGACER_MSI_ADMISSION_SOURCE=str(source)))
        source_name = "ui-only.msi"
        sources = {name: out / name for name in (source_name, "scheduled-action.msi")}
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    manifest = json.loads(ui.manifest_path12().read_bytes())
    assert baseline["passed"] and baseline["build_id"] == manifest["build_id"]
    fixture = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{revision}-compact"
               / baseline["owned_fixture"] / "owned.img")
    work, disk, clone_proof = clone(ui, fixture, "m1412-msi-action-admission")
    downloads = {}
    volume = StoppedDisk(disk, library())
    try:
        for name, source in sources.items():
            data = source.read_bytes()
            volume.put("/Users/Owner/Downloads/" + name, data)
            downloads[name] = hashlib.sha256(data).hexdigest()
    finally:
        volume.close()

    def select_app(guest, pointer, root):
        pointer.desktop(12208, True)
        entries = f.entries(guest)
        roots = sorted((path for path in entries if path.startswith("/Applications/Windows/{")
                        and path.count("/") == 3), key=lambda path: entries[path]["index"])
        pointer.desktop(12200 + roots.index(root), True)

    def run_probe(guest, pointer, root, leaf="environment-reader.exe"):
        select_app(guest, pointer, root)
        executable = root + "/" + leaf
        pointer.desktop(12301, True)
        row = 55000 + f.entries(guest)[executable]["index"]
        for _ in range(128):
            if any(control[5] == row for control in f.controls(guest)):
                pointer.desktop(row, True)
                break
            pointer.desktop(54023, True)
        else:
            raise AssertionError("Environment probe not visible in installed app picker")
        console = task(guest, pointer, 54011)
        if leaf == "environment-reader.exe":
            assert "M1412_MSI_PRIVATE_ENVIRONMENT_PASS" in console
        return console

    boot = ui.guest(work / "native", disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
    ui.s.normal_boot(boot)
    with boot as guest:
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "windows apps", 19)

        def choose(name, button=12013):
            if button is not None:
                pointer.desktop(button, True)
            assert c.flag(guest, "picker12") == 9
            pointer.desktop(54019, True)
            c.key(guest, "ctrl", "a")
            c.type_text(guest, "/Users/Owner/Downloads")
            c.key(guest, "ret")
            pointer.drain()
            path = "/Users/Owner/Downloads/" + name
            row = 55000 + f.entries(guest)[path]["index"]
            for _ in range(128):
                if any(control[5] == row for control in f.controls(guest)):
                    pointer.desktop(row, True)
                    pointer.desktop(54011, True)
                    return
                pointer.desktop(54023, True)
            raise AssertionError(f"Installer missing from picker: {name}")

        if not args.environment and not args.original_msi:
            choose("scheduled-action.msi")
            original = f.entries(guest)
            marker = len(guest.log())
            pointer.desktop(12000, True, settle=False)
            guest.wait("M8_JOB_FAILED", marker, 120)
            address, _ = ui.symbol("info8", installed=True)
            message = ui.memory(guest, address + 304, 192).split(b"\0", 1)[0].decode()
            assert message == "MSI requires an execute-sequence custom action that is not implemented.", message
            assert f.entries(guest) == original

        if args.dependency_install:
            pointer.desktop(12001, True)
            assert "MSI" in task(guest, pointer, 12003, timeout=600)
            if args.private_x86_msi:
                choose(source_name)
                before = f.entries(guest)
                assert "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" in task(guest, pointer, 12000)
                pointer.desktop(12001, True)
                marker = len(guest.log())
                pointer.desktop(12003, True, settle=False)
                guest.wait("M8_JOB_FAILED", marker, timeout=120)
                pointer.drain()
                address, _ = ui.symbol("info8", installed=True)
                message = ui.memory(guest, address + 304, 192).split(b"\0", 1)[0].decode()
                assert message == "An x86 MSI requires an explicitly selected installed app.", message
                after = f.entries(guest)
                changed = {path for path in before.keys() | after.keys()
                           if before.get(path) != after.get(path)}
                generation = "/Data/Windows/InstallGenerations/{23170F69-40C1-2701-2606-000001000000}"
                assert changed <= {generation}, changed
            if args.dependency_peer or args.private_x86_msi:
                choose(PACKAGE)
                assert "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" in task(guest, pointer, 12000)
                pointer.desktop(12001, True)
                task(guest, pointer, 12003, timeout=600)
                assert B + "/product.bin" in f.entries(guest)
            if args.dependency_context:
                pointer.desktop(12208, True)
                entries = f.entries(guest)
                roots = sorted((path for path in entries if path.startswith("/Applications/Windows/{")
                                and path.count("/") == 3), key=lambda path: entries[path]["index"])
                row = 12200 + roots.index(dependency_target)
                x, y, width, height, _, _ = next(control for control in f.controls(guest)
                                                 if control[5] == row)
                scale = ui.integer(guest, "scale73", True)
                pointer.move((x + width // 2) * scale // 2, (y + height // 2) * scale // 2)
                pointer.drain()
                for down in (True, False):
                    guest.qmp("input-send-event", {"events": [
                        {"type": "btn", "data": {"down": down, "button": "right"}}]})
                    pointer.drain()
                assert c.flag(guest, "context11")
                c.key(guest, "ret")
                pointer.drain()
                choose(source_name, button=None)
            else:
                select_app(guest, pointer, dependency_target)
                choose(source_name, button=12304)
        else:
            choose(source_name)
        original = f.entries(guest)
        assert "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" in task(guest, pointer, 12000)
        assert f.entries(guest) == original
        pointer.desktop(12001, True)
        assert "M147_ORIGINAL_DEFERRED_BODY" not in task(guest, pointer, 12003, timeout=600)
        installed = f.entries(guest)
        if args.dependency_install:
            if args.private_x86_msi:
                prefix = dependency_target + "/Dependencies/"
                roots = [path.removesuffix("/product.bin") for path in installed
                         if path.startswith(prefix) and path.endswith("/product.bin")]
                component, = roots
                assert not any(path == component.replace(prefix, "/Applications/Windows/")
                               for path in installed)
            else:
                component = PRODUCT + "/Dependencies/" + PRODUCT.rsplit("/", 1)[-1]
            assert component + "/product.bin" in installed
            assert component + "/7z.exe" in installed
            assert PRODUCT + "/product.bin" in installed
            if args.dependency_peer:
                peer_component = B + "/Dependencies/" + PRODUCT.rsplit("/", 1)[-1]
                assert not any(path.startswith(B + "/Dependencies") for path in installed)
                if args.dependency_advanced:
                    choose(source_name)
                else:
                    select_app(guest, pointer, B)
                    choose(source_name, button=12304)
                before_peer = f.entries(guest)
                assert "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" in task(guest, pointer, 12000)
                assert f.entries(guest) == before_peer
                if args.dependency_advanced:
                    pointer.desktop(12306, True)
                    roots = sorted((root for root in (PRODUCT, B)),
                                   key=lambda root: before_peer[root]["index"])
                    pointer.desktop(12200 + roots.index(B), True)
                    pointer.desktop(12004, True)
                    assert f.entries(guest) == before_peer
                    pointer.desktop(12306, True)
                    pointer.desktop(12200 + roots.index(B), True)
                else:
                    pointer.desktop(12001, True)
                task(guest, pointer, 12003, timeout=600)
                installed = f.entries(guest)
                assert peer_component + "/product.bin" in installed
                assert peer_component + "/7z.dll" in installed
        elif args.original_msi:
            products = [path for path in installed.keys() - original.keys()
                        if path.startswith("/Applications/Windows/") and path.endswith("/product.bin")]
            assert len(products) == 1, products
            registration = products[0]
            root = registration.rsplit("/", 1)[0]
            assert root + "/.EngacerMSI/source.msi" in installed
            if args.check_msp_metadata:
                for patch_name, expected in (
                    ("engacer-m1412-matching.msp", "A transform matches this installed version."),
                    ("engacer-m1412-unrelated.msp", "The patch does not target this installed application or version."),
                ):
                    select_app(guest, pointer, root)
                    before_patch = f.entries(guest)
                    marker = len(guest.log())
                    choose(patch_name)
                    guest.wait("M8_JOB_FAILED", marker, 120)
                    address, _ = ui.symbol("info8", installed=True)
                    message = ui.memory(guest, address + 304, 192).split(b"\0", 1)[0].decode()
                    assert message.startswith(expected), message
                    if patch_name == "engacer-m1412-matching.msp":
                        from window144_native import output
                        details = output(guest)
                        assert "MSP staged Property changes: 1" in details, details
                        assert "MSP staged File changes: 1" in details, details
                        assert "MSP staged Media changes: 1" in details, details
                        assert "MSP staged PatchPackage changes: 1" in details, details
                        assert "MSP embedded cabinet members: 1" in details, details
                        assert "MSP decoded cabinet members: 1" in details, details
                        assert "MSP verified original private files: 1" in details, details
                        assert "MSP prepared replacement journal records: 1" in details, details
                        if args.delta_msp:
                            assert "MSP reconstructed PA19 files: 1" in details, details
                        assert "MSP staged product version: 26.7.0" in details, details
                    assert f.entries(guest) == before_patch
                if args.apply_msp_replacements:
                    select_app(guest, pointer, root)
                    marker = len(guest.log())
                    choose("engacer-m1412-matching.msp")
                    guest.wait("M8_JOB_FAILED", marker, 120)
                    pointer.drain()
                    assert any(control[5] == 12311 for control in f.controls(guest))
                    before_apply = f.entries(guest)
                    pointer.desktop(12311, True)
                    assert f.entries(guest) == before_apply
                    if args.interrupt_msp:
                        marker = len(guest.log())
                        pointer.desktop(12003, True, settle=False)
                        guest.wait("Staging verified patch replacements.", marker, 120)
                        guest.qmp("stop")
                        paused = f.entries(guest)
                        assert root + "/.EngacerMSI/maintenance" in paused
                        assert paused[root + "/History.txt"] == before_apply[root + "/History.txt"]
                        assert paused[registration] == before_apply[registration]
                        assert not any(path.endswith("}.msp") and path.startswith(root) for path in paused)
                        try:
                            guest.qmp("quit")
                        except (EOFError, OSError):
                            pass
                    else:
                        task(guest, pointer, 12003, timeout=600)
                        after_apply = f.entries(guest)
                        assert root + "/.EngacerMSI/{12345678-0000-0000-0000-123456789012}.msp" in after_apply
                        assert after_apply[root + "/History.txt"] != before_apply[root + "/History.txt"]
                        assert after_apply[root + "/7z.exe"] == before_apply[root + "/7z.exe"]
        else:
            assert PRODUCT + "/7z.exe" in installed
            assert PRODUCT + "/product.bin" in installed
    report = dict(passed=True, build_id=manifest["build_id"], source_commit=manifest["source_commit"],
                  iso_sha256=baseline["iso_sha256"], clone=clone_proof, fixture_sha256=downloads,
                  review_kept_disk_entries=True)
    if args.private_x86_msi:
        image = ui.s.s.document(disk, component + "/7z.exe", 4 * 1024 * 1024)
        cached = ui.s.s.document(disk, component + "/.EngacerMSI/source.msi", 16 * 1024 * 1024)
        offset, = struct.unpack_from("<I", image, 60)
        assert image[offset:offset+4] == b"PE\0\0"
        assert struct.unpack_from("<H", image, offset+4) == (0x014c,)
        assert struct.unpack_from("<H", image, offset+24) == (0x010b,)
        assert hashlib.sha256(cached).hexdigest() == downloads[source_name]
        report.update(private_x86_component=component, payload_machine="x86", standalone_refused=True,
                      executable_sha256=hashlib.sha256(image).hexdigest(),
                      observer_sha256=hashlib.sha256(Path(__file__).read_bytes()).hexdigest())
        if args.activate_x86_fixture:
            assert image == (helper_files / "helper32.exe").read_bytes()
            volume = StoppedDisk(disk, library())
            try:
                volume.put(dependency_target + "/x86-parent.exe", (helper_files / "x86-parent.exe").read_bytes())
            finally:
                volume.close()
            activation = ui.guest(work / "activate-private-x86", disk, media="installed",
                                  ready="M7_DESKTOP_READY", ram=128)
            ui.s.normal_boot(activation)
            with activation as guest:
                pointer = ui.Pointer(guest)
                pointer.drain()
                c.key(guest, "esc")
                t.close_all(guest, pointer)
                t.launch(guest, pointer, "windows apps", 19)
                console = run_probe(guest, pointer, dependency_target, "x86-parent.exe")
                assert "M1410_NATIVE_I386_THUNK_PASS" in console
                assert "M1410_X64_PARENT_I386_CHILD_PASS" in console
            report["installed_private_x86_helper_output"] = console
        owner_receipts = {owner: ui.s.s.document(disk, owner + "/product.bin", 1024 * 1024)
                          for owner in (PRODUCT, dependency_target)}
        volume_lib = library(("remove",))
        volume = StoppedDisk(disk, volume_lib)
        try:
            assert volume_lib.v6_remove(ctypes.byref(volume.volume), (component + "/7z.exe").encode()) == 0
        finally:
            volume.close()
        repair = ui.guest(work / "repair-private-x86", disk, media="installed",
                          ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(repair)
        with repair as guest:
            pointer = ui.Pointer(guest)
            pointer.drain()
            c.key(guest, "esc")
            t.close_all(guest, pointer)
            t.launch(guest, pointer, "windows apps", 19)
            select_app(guest, pointer, dependency_target)
            pointer.desktop(12305, True)
            pointer.desktop(12200, True)
            pointer.desktop(12302, True)
            task(guest, pointer, 12003, timeout=600)
        assert ui.s.s.document(disk, component + "/7z.exe", 4 * 1024 * 1024) == image
        report["private_x86_repaired_from_cached_msi"] = True
        removal = ui.guest(work / "remove-private-x86", disk, media="installed",
                           ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(removal)
        with removal as guest:
            pointer = ui.Pointer(guest)
            pointer.drain()
            c.key(guest, "esc")
            t.close_all(guest, pointer)
            t.launch(guest, pointer, "windows apps", 19)
            select_app(guest, pointer, dependency_target)
            pointer.desktop(12305, True)
            pointer.desktop(12200, True)
            pointer.desktop(12002, True)
            task(guest, pointer, 12003, timeout=600)
        reboot = ui.guest(work / "after-private-x86-removal", disk, media="installed",
                          ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(reboot)
        with reboot as guest:
            entries = f.entries(guest)
            assert all(owner + "/product.bin" in entries for owner in owner_receipts)
            assert not any(path == component or path.startswith(component + "/") for path in entries)
        for owner, receipt in owner_receipts.items():
            assert ui.s.s.document(disk, owner + "/product.bin", 1024 * 1024) == receipt
        report.update(private_x86_removed_after_restart=True, x64_app_receipts_unchanged=True)
    if args.check_msp_metadata:
        report["patch_matching_and_unrelated_unchanged"] = True
        report["staged_patch_property_version"] = "26.7.0"
        report["staged_patch_tables"] = {"Property": 1, "File": 1, "Media": 1, "PatchPackage": 1}
        report["embedded_patch_cabinet_members"] = 1
        report["decoded_patch_cabinet_members"] = 1
        report["verified_original_patch_targets"] = 1
        report["prepared_patch_journal_replacements"] = 1
        if args.apply_msp_replacements:
            expected_contents = contents
            if args.interrupt_msp:
                retry = ui.guest(work / "retry-interrupted-patch", disk, media="installed",
                                 ready="M7_DESKTOP_READY", ram=128)
                ui.s.normal_boot(retry)
                with retry as guest:
                    pointer = ui.Pointer(guest)
                    pointer.drain()
                    c.key(guest, "esc")
                    t.close_all(guest, pointer)
                    t.launch(guest, pointer, "windows apps", 19)
                    select_app(guest, pointer, root)
                    marker = len(guest.log())
                    choose("engacer-m1412-matching.msp")
                    guest.wait("M8_JOB_FAILED", marker, 120)
                    pointer.drain()
                    pointer.desktop(12311, True)
                    task(guest, pointer, 12003, timeout=600)
                    assert not any(path.startswith(root + "/.EngacerMSI/maintenance") for path in f.entries(guest))
                report["interrupted_msp_kept_original_and_retried_after_restart"] = True
            patch = root + "/.EngacerMSI/{12345678-0000-0000-0000-123456789012}.msp"
            assert ui.s.s.document(disk, root + "/History.txt", 4 * 1024 * 1024) == expected_contents
            cached_patch = ui.s.s.document(disk, patch, 1024 * 1024)
            assert hashlib.sha256(cached_patch).hexdigest() == downloads["engacer-m1412-matching.msp"]
            report["published_patch_payload_sha256"] = hashlib.sha256(expected_contents).hexdigest()
            report["published_patch_cache_sha256"] = hashlib.sha256(cached_patch).hexdigest()
            before_journal = ui.s.s.document(disk, registration, 1024 * 1024)
            original_exe = ui.s.s.document(disk, root + "/7z.exe", 1024 * 1024)
            volume = StoppedDisk(disk, library())
            try:
                volume.put(root + "/History.txt", b"interrupted write")
                volume.put(root + "/7z.exe", bytes([original_exe[0] ^ 1]) + original_exe[1:])
            finally:
                volume.close()
            repair = ui.guest(work / "repair-patched-app", disk, media="installed",
                              ready="M7_DESKTOP_READY", ram=128)
            ui.s.normal_boot(repair)
            with repair as guest:
                pointer = ui.Pointer(guest)
                pointer.drain()
                c.key(guest, "esc")
                t.close_all(guest, pointer)
                t.launch(guest, pointer, "windows apps", 19)
                select_app(guest, pointer, root)
                pointer.desktop(12302, True)
                if args.interrupt_msp:
                    before_repair = f.entries(guest)
                    marker = len(guest.log())
                    pointer.desktop(12003, True, settle=False)
                    guest.wait("Staging repair from the saved patch.", marker, 120)
                    guest.qmp("stop")
                    paused = f.entries(guest)
                    assert root + "/.EngacerMSI/maintenance" in paused
                    for target in (root + "/History.txt", root + "/7z.exe", registration, patch):
                        assert paused[target] == before_repair[target]
                    try:
                        guest.qmp("quit")
                    except (EOFError, OSError):
                        pass
                else:
                    task(guest, pointer, 12003, timeout=600)
            if args.interrupt_msp:
                retry = ui.guest(work / "retry-interrupted-patch-repair", disk, media="installed",
                                 ready="M7_DESKTOP_READY", ram=128)
                ui.s.normal_boot(retry)
                with retry as guest:
                    pointer = ui.Pointer(guest)
                    pointer.drain()
                    c.key(guest, "esc")
                    t.close_all(guest, pointer)
                    t.launch(guest, pointer, "windows apps", 19)
                    select_app(guest, pointer, root)
                    pointer.desktop(12302, True)
                    task(guest, pointer, 12003, timeout=600)
                    assert not any(path.startswith(root + "/.EngacerMSI/maintenance") for path in f.entries(guest))
                report["interrupted_msp_repair_retried_after_restart"] = True
            assert ui.s.s.document(disk, root + "/History.txt", 4 * 1024 * 1024) == expected_contents
            assert ui.s.s.document(disk, root + "/7z.exe", 1024 * 1024) == original_exe
            assert ui.s.s.document(disk, registration, 1024 * 1024) == before_journal
            assert ui.s.s.document(disk, patch, 1024 * 1024) == cached_patch
            report["repaired_patch_and_original_files_from_private_sources"] = True
    if args.dependency_context:
        report["context_dependency_target_confirmed"] = True
    if args.dependency_advanced:
        report["advanced_dependency_target_confirmed"] = True
    if args.original_msi and not args.private_x86_msi:
        if args.extended_fat:
            with args.original_msi.open("rb") as package:
                header = package.read(512)
            report["compound_file"] = {
                "package_bytes": args.original_msi.stat().st_size,
                "fat_sectors": int.from_bytes(header[44:48], "little"),
                "extended_fat_sectors": int.from_bytes(header[72:76], "little"),
            }
        cached = ui.s.s.document(disk, root + "/.EngacerMSI/source.msi", 16 * 1024 * 1024)
        assert hashlib.sha256(cached).hexdigest() == downloads[source_name]
        journal = ui.s.s.document(disk, registration, 1024 * 1024)
        assert len(journal) > 1024
        report.update(product_root=root, cached_source_matches=True,
                      registration_sha256=hashlib.sha256(journal).hexdigest())
        if args.extended_fat:
            boot = ui.guest(work / "extended-fat-maintenance", disk, media="installed",
                            ready="M7_DESKTOP_READY", ram=128)
            ui.s.normal_boot(boot)
            with boot as guest:
                pointer = ui.Pointer(guest)
                pointer.drain()
                c.key(guest, "esc")
                t.close_all(guest, pointer)
                t.launch(guest, pointer, "windows apps", 19)
                select_app(guest, pointer, root)
                pointer.desktop(12302, True)
                task(guest, pointer, 12003, timeout=600)
                pointer.desktop(12002, True)
                task(guest, pointer, 12003, timeout=600)
                assert not any(path == root or path.startswith(root + "/") for path in f.entries(guest))
            report.update(extended_fat_cached_repair=True, extended_fat_removed=True)
    elif args.environment:
        if args.resume_publication:

            registration = PRODUCT + "/product.bin"
            ready = PRODUCT + "/.EngacerMSI/finalize.bin"
            journal = ui.s.s.document(disk, registration, 1024 * 1024)
            assert int.from_bytes(journal[920:928], "little") > 0
            lib = library(["remove"])
            volume = StoppedDisk(disk, lib)
            try:
                # Model an interruption between the two native publication moves.
                volume.put(ready, journal)
                assert lib.v6_remove(ctypes.byref(volume.volume), registration.encode()) == 0
            finally:
                volume.close()
            resume = ui.guest(work / "resume", disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
            ui.s.normal_boot(resume)
            with resume as guest:
                pointer = ui.Pointer(guest)
                pointer.drain()
                c.key(guest, "esc")
                t.close_all(guest, pointer)
                t.launch(guest, pointer, "windows apps", 19)
                pointer.desktop(12208, True)
                pointer.desktop(12200, True)
                pointer.desktop(12002, True)
                task(guest, pointer, 12003, timeout=600)
                entries = f.entries(guest)
                assert registration in entries and ready not in entries
            assert ui.s.s.document(disk, registration, 1024 * 1024) == journal
            report.update(resumed_seeded_publication_after_restart=True,
                          published_journal_sha256=hashlib.sha256(journal).hexdigest())
        roots = [PRODUCT, B] if args.dependency_peer else [PRODUCT]
        volume = StoppedDisk(disk, library(["remove"]) if args.owned_empty_folder else library())
        try:
            if args.owned_empty_folder:
                path = (PRODUCT + "/OwnedEmpty").encode()
                assert any(item.kind == 2 and item.path == path for item in volume.volume.entries)
                assert volume.lib.v6_remove(ctypes.byref(volume.volume), path) == 0
            for root in roots:
                volume.put(root + "/environment-reader.exe", probe.read_bytes())
        finally:
            volume.close()
        boot = ui.guest(work / "environment-cold", disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(boot)
        with boot as guest:
            pointer = ui.Pointer(guest)
            pointer.drain()
            c.key(guest, "esc")
            t.close_all(guest, pointer)
            t.launch(guest, pointer, "windows apps", 19)
            for root in roots:
                run_probe(guest, pointer, root)
            if args.owned_empty_folder:
                assert PRODUCT + "/OwnedEmpty" not in f.entries(guest)
                pointer.desktop(12302, True)
                task(guest, pointer, 12003, timeout=600)
                assert PRODUCT + "/OwnedEmpty" in f.entries(guest)
                report["authored_empty_folder_repaired"] = True
            if not args.dependency_install:
                pointer.desktop(12002, True)
                task(guest, pointer, 12003, timeout=600)
                assert not any(path == PRODUCT or path.startswith(PRODUCT + "/") for path in f.entries(guest))
        report.update(private_environment_verified_after_restart=True,
                      private_root_removed=not args.dependency_install,
                      probe_sha256=hashlib.sha256(probe.read_bytes()).hexdigest())
        if args.dependency_install:
            journal = ui.s.s.document(disk, component + "/product.bin", 1024 * 1024)
            assert journal[928:966].decode() == PRODUCT.rsplit("/", 1)[-1]
            report.update(owner_bound_dependency_installed=True, component_root=component,
                          installed_dependency_dll_loaded=args.dependency_library)
            if args.dependency_peer:
                peer_journal = ui.s.s.document(disk, peer_component + "/product.bin", 1024 * 1024)
                assert peer_journal[928:966].decode() == B.rsplit("/", 1)[-1]
                digest = {}
                extent = {}
                volume = StoppedDisk(disk, library())
                try:
                    for root in (component, peer_component):
                        path = root + "/7z.dll"
                        entry = next(item for item in volume.volume.entries
                                     if item.kind == 1 and item.path.decode() == path)
                        volume.file.seek(volume.offset + entry.first * 4096)
                        digest[path] = hashlib.sha256(volume.file.read(entry.size)).hexdigest()
                        extent[path] = (entry.first, entry.first + (entry.size + 4095) // 4096)
                finally:
                    volume.close()
                left, right = sorted(extent.values())
                assert left[1] <= right[0] and len(set(digest.values())) == 1
                report.update(two_apps_loaded_own_dependency=True, dependency_dll_sha256=digest,
                              dependency_dll_extent=extent)
                if args.dependency_repair:
                    dll = component + "/7z.dll"
                    peer_dll = peer_component + "/7z.dll"
                    expected = ui.s.s.document(disk, dll, 16 * 1024 * 1024)
                    assert hashlib.sha256(expected).hexdigest() == digest[dll]
                    damaged = bytes([expected[0] ^ 1]) + expected[1:]
                    volume = StoppedDisk(disk, library())
                    try:
                        volume.put(dll, damaged)
                    finally:
                        volume.close()
                    repair = ui.guest(work / "repair-dependency", disk, media="installed",
                                      ready="M7_DESKTOP_READY", ram=128)
                    ui.s.normal_boot(repair)
                    with repair as guest:
                        pointer = ui.Pointer(guest)
                        pointer.drain()
                        c.key(guest, "esc")
                        t.close_all(guest, pointer)
                        t.launch(guest, pointer, "windows apps", 19)
                        select_app(guest, pointer, PRODUCT)
                        pointer.desktop(12305, True)
                        pointer.desktop(12200, True)
                        pointer.desktop(12302, True)
                        task(guest, pointer, 12003, timeout=600)
                    assert ui.s.s.document(disk, dll, 16 * 1024 * 1024) == expected
                    assert hashlib.sha256(ui.s.s.document(disk, peer_dll, 16 * 1024 * 1024)).hexdigest() == digest[peer_dll]
                    assert ui.s.s.document(disk, component + "/product.bin", 1024 * 1024) == journal
                    assert ui.s.s.document(disk, peer_component + "/product.bin", 1024 * 1024) == peer_journal
                    report.update(dependency_dll_repaired=True, peer_dependency_unchanged_after_repair=True)
                if args.dependency_update:
                    updating = ui.guest(work / "update-dependency", disk, media="installed",
                                        ready="M7_DESKTOP_READY", ram=128)
                    ui.s.normal_boot(updating)
                    with updating as guest:
                        pointer = ui.Pointer(guest)
                        pointer.drain()
                        c.key(guest, "esc")
                        t.close_all(guest, pointer)
                        t.launch(guest, pointer, "windows apps", 19)
                        select_app(guest, pointer, PRODUCT)
                        pointer.desktop(12305, True)
                        pointer.desktop(12200, True)
                        choose(update.name)
                        assert "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" in task(guest, pointer, 12000)
                        pointer.desktop(12303, True)
                        task(guest, pointer, 12003, timeout=600)
                        for root in (PRODUCT, B):
                            run_probe(guest, pointer, root)
                    dll = component + "/7z.dll"
                    peer_dll = peer_component + "/7z.dll"
                    def dll_hash(path):
                        return hashlib.sha256(ui.s.s.document(disk, path, 16 * 1024 * 1024)).hexdigest()
                    assert dll_hash(dll) == upgrade["image_sha256"] != digest[dll]
                    assert dll_hash(peer_dll) == digest[peer_dll]
                    assert ui.s.s.document(disk, peer_component + "/product.bin", 1024 * 1024) == peer_journal
                    report.update(dependency_dll_updated=True, updated_dll_sha256=upgrade["image_sha256"],
                                  peer_dependency_unchanged_after_update=True)
                if args.dependency_remove:
                    removal = ui.guest(work / "remove-dependency", disk, media="installed",
                                       ready="M7_DESKTOP_READY", ram=128)
                    ui.s.normal_boot(removal)
                    with removal as guest:
                        pointer = ui.Pointer(guest)
                        pointer.drain()
                        c.key(guest, "esc")
                        t.close_all(guest, pointer)
                        t.launch(guest, pointer, "windows apps", 19)
                        select_app(guest, pointer, PRODUCT)
                        pointer.desktop(12305, True)
                        pointer.desktop(12200, True)
                        pointer.desktop(12002, True)
                        task(guest, pointer, 12003, timeout=600)
                        entries = f.entries(guest)
                        assert PRODUCT + "/product.bin" in entries
                        assert peer_component + "/product.bin" in entries
                        assert not any(path == component or path.startswith(component + "/") for path in entries)
                    assert ui.s.s.document(disk, peer_component + "/product.bin", 1024 * 1024) == peer_journal
                    removed_out = out / "removed-probe"
                    removed_out.mkdir(exist_ok=True)
                    removed = build_probe(removed_out, removed=True).read_bytes()
                    volume = StoppedDisk(disk, library())
                    try:
                        volume.put(PRODUCT + "/environment-reader.exe", removed)
                    finally:
                        volume.close()
                    reboot = ui.guest(work / "after-dependency-removal", disk, media="installed",
                                      ready="M7_DESKTOP_READY", ram=128)
                    ui.s.normal_boot(reboot)
                    with reboot as guest:
                        pointer = ui.Pointer(guest)
                        pointer.drain()
                        c.key(guest, "esc")
                        t.close_all(guest, pointer)
                        t.launch(guest, pointer, "windows apps", 19)
                        for root in (PRODUCT, B):
                            run_probe(guest, pointer, root)
                    report.update(removed_dependency_unavailable_after_restart=True,
                                  peer_dependency_activated_after_removal=True)
    elif not args.private_x86_msi:
        report.update(scheduled_action_refusal=message, refused_without_disk_changes=True,
                      package_with_ui_only_action_installed=True)
    if args.remove_patched_app:
        document_path = "/Users/Owner/Documents/MSP-removal-neighbor.txt"
        document_data = b"Keep this document outside the installed app."
        volume = StoppedDisk(disk, library())
        try:
            volume.put(document_path, document_data)
        finally:
            volume.close()
        removal = ui.guest(work / "remove-patched-app", disk, media="installed",
                           ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(removal)
        with removal as guest:
            pointer = ui.Pointer(guest)
            pointer.drain()
            c.key(guest, "esc")
            t.close_all(guest, pointer)
            t.launch(guest, pointer, "windows apps", 19)
            select_app(guest, pointer, root)
            pointer.desktop(12002, True)
            task(guest, pointer, 12003, timeout=600)
            assert not any(path == root or path.startswith(root + "/") for path in f.entries(guest))
        cold = ui.guest(work / "verify-removed-patched-app", disk, media="installed",
                        ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(cold)
        with cold as guest:
            entries = f.entries(guest)
            assert not any(path == root or path.startswith(root + "/") for path in entries)
            assert patch not in entries and document_path in entries
        assert ui.s.s.document(disk, document_path, 4096) == document_data
        report["removed_patched_app_and_cache_after_restart"] = True
        report["unrelated_document_preserved"] = True
    (out / "results.json").write_bytes((json.dumps(report, indent=2) + "\n").encode())
    print(json.dumps(report, indent=2), flush=True)


if __name__ == "__main__":
    main()
