"""Exercise native MSI review and installation through the original file picker."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

import replay7

ROOT = Path(__file__).resolve().parents[2]
IMAGE = "EngacerOS-M14STAGE12"
STAGE = ROOT / "build/m14-native/stage12"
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
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--environment", action="store_true", help="Verify private MSI environment effects")
    mode.add_argument("--original-msi", type=Path, help="Verify an unchanged package through native review and install")
    parser.add_argument("--dependency-install", action="store_true",
                        help="Install an MSI under an explicitly chosen installed app")
    parser.add_argument("--dependency-library", action="store_true",
                        help="Load an installed dependency DLL through the app-local search")
    parser.add_argument("--resume-publication", action="store_true",
                        help="Cold-start the durable finalization checkpoint")
    args = parser.parse_args()
    if args.dependency_install and (not args.environment or args.resume_publication):
        parser.error("--dependency-install requires --environment without --resume-publication")
    if args.dependency_library and not args.dependency_install:
        parser.error("--dependency-library requires --dependency-install")
    if args.resume_publication and not args.environment:
        parser.error("--resume-publication requires --environment")
    replay7.REPLACEMENTS += [("EngacerOS-M14STAGE7", IMAGE), ("m14stage7", "m14stage12")]
    sys.meta_path.insert(0, replay7.ReplayLoader())
    from window144_native import StoppedDisk, c, clone, f, t, task, ui
    from fixture1 import library

    if args.dependency_install:
        out = STAGE / "msi-dependency-install"
    elif args.original_msi:
        out = STAGE / "msi-original-source"
    else:
        out = STAGE / ("msi-private-environment" if args.environment else "msi-action-admission")
    out.mkdir(exist_ok=True)
    if args.environment:
        from msi_environment1412_fixture import build, build_probe
        source_name = build(out / "private-environment.msi", dependency=args.dependency_install).name
        probe = build_probe(out, library=args.dependency_library)
        sources = {source_name: out / source_name}
    elif args.original_msi:
        source_name = args.original_msi.name
        sources = {source_name: args.original_msi}
    else:
        source = ROOT / "third_party/7zip/7z2606-x64.msi"
        subprocess.run(["pwsh", "-NoProfile", "-NonInteractive", "-Command", SCRIPT], check=True,
                       env=dict(os.environ, ENGACER_MSI_ADMISSION_FIXTURES=str(out),
                                ENGACER_MSI_ADMISSION_SOURCE=str(source)))
        source_name = "ui-only.msi"
        sources = {name: out / name for name in (source_name, "scheduled-action.msi")}
    baseline = json.loads((STAGE / "compact/results.json").read_bytes())
    manifest = json.loads(ui.manifest_path12().read_bytes())
    assert baseline["passed"] and baseline["build_id"] == manifest["build_id"]
    fixture = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage12-compact"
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

    boot = ui.guest(work / "native", disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
    ui.s.normal_boot(boot)
    with boot as guest:
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "windows apps", 19)

        def choose(name, button=12013):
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
            pointer.desktop(12208, True)
            pointer.desktop(12200, True)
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
            component = PRODUCT + "/Dependencies/" + PRODUCT.rsplit("/", 1)[-1]
            assert component + "/product.bin" in installed
            assert component + "/7z.exe" in installed
            assert PRODUCT + "/product.bin" in installed
        elif args.original_msi:
            products = [path for path in installed.keys() - original.keys()
                        if path.startswith("/Applications/Windows/") and path.endswith("/product.bin")]
            assert len(products) == 1, products
            registration = products[0]
            root = registration.rsplit("/", 1)[0]
            assert root + "/.EngacerMSI/source.msi" in installed
        else:
            assert PRODUCT + "/7z.exe" in installed
            assert PRODUCT + "/product.bin" in installed
    report = dict(passed=True, build_id=manifest["build_id"], source_commit=manifest["source_commit"],
                  iso_sha256=baseline["iso_sha256"], clone=clone_proof, fixture_sha256=downloads,
                  review_kept_disk_entries=True)
    if args.original_msi:
        cached = ui.s.s.document(disk, root + "/.EngacerMSI/source.msi", 16 * 1024 * 1024)
        assert hashlib.sha256(cached).hexdigest() == downloads[source_name]
        journal = ui.s.s.document(disk, registration, 1024 * 1024)
        assert len(journal) > 1024
        report.update(product_root=root, cached_source_matches=True,
                      registration_sha256=hashlib.sha256(journal).hexdigest())
    elif args.environment:
        if args.resume_publication:
            import ctypes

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
        executable = PRODUCT + "/environment-reader.exe"
        volume = StoppedDisk(disk, library())
        try:
            volume.put(executable, probe.read_bytes())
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
            pointer.desktop(12208, True)
            pointer.desktop(12200, True)
            pointer.desktop(12301, True)
            row = 55000 + f.entries(guest)[executable]["index"]
            for _ in range(128):
                if any(control[5] == row for control in f.controls(guest)):
                    pointer.desktop(row, True)
                    break
                pointer.desktop(54023, True)
            else:
                raise AssertionError("Environment probe not visible in installed app picker")
            assert "M1412_MSI_PRIVATE_ENVIRONMENT_PASS" in task(guest, pointer, 54011)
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
    else:
        report.update(scheduled_action_refusal=message, refused_without_disk_changes=True,
                      package_with_ui_only_action_installed=True)
    (out / "results.json").write_bytes((json.dumps(report, indent=2) + "\n").encode())
    print(json.dumps(report, indent=2), flush=True)


if __name__ == "__main__":
    main()
