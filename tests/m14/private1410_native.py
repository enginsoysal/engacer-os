"""Exercise identical DLL, registry and temporary names in two installed bundles."""
import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path
import struct
import sys
import traceback

import replay7
from private1410_build import build

ROOT = Path(__file__).resolve().parents[2]
APP = "/Applications/Windows/"
A = APP + "{23170F69-40C1-2702-2606-000001000000}"
B = APP + "{A23B657D-838B-4C9B-8F9D-386E50C1A76B}"
DLL = "/System/System32/bundle-test.dll"
PACKAGE = "npp.8.9.9.1.Installer.x64.msi"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stage", type=int, choices=(10, 12), default=10)
    parser.add_argument("--image-revision", choices=("stage12private", "stage13x"),
                        help="Run the same private-app isolation probe on an isolated candidate image")
    request_check = parser.add_mutually_exclusive_group()
    request_check.add_argument("--verify-request-removal", action="store_true")
    request_check.add_argument("--verify-request-resolution", action="store_true")
    parser.add_argument("--verify-request-assistance", action="store_true")
    parser.add_argument("--verify-request-download", action="store_true")
    parser.add_argument("--install-original-download", action="store_true")
    parser.add_argument("--verify-private-system64", action="store_true")
    parser.add_argument("--verify-private-environment", action="store_true")
    parser.add_argument("--reject-msi-template", type=Path, help="MSI fixture declaring a non-x64 platform")
    args = parser.parse_args()
    number = args.stage
    if (args.verify_request_removal or args.verify_private_system64 or
            args.verify_private_environment or args.reject_msi_template) and number != 12:
        parser.error("Dependency checks require --stage 12")
    if args.verify_request_resolution and not args.verify_private_system64:
        parser.error("--verify-request-resolution requires --verify-private-system64")
    if args.verify_request_assistance and (number != 12 or not args.verify_request_resolution):
        parser.error("--verify-request-assistance requires the stage 12 request-resolution test")
    if args.verify_request_download and not args.verify_request_assistance:
        parser.error("--verify-request-download requires --verify-request-assistance")
    if args.install_original_download and not args.verify_request_download:
        parser.error("--install-original-download requires --verify-request-download")
    if args.image_revision and number != 12:
        parser.error("--image-revision requires --stage 12")
    stage_name = args.image_revision or f"stage{number}"
    stage = ROOT / "build/m14-native" / stage_name
    replay7.REPLACEMENTS += [("EngacerOS-M14STAGE7", f"EngacerOS-M14{stage_name.upper()}"),
                             ("m14stage7", f"m14{stage_name}")]
    loader = replay7.ReplayLoader()
    sys.meta_path.insert(0, loader)
    try:
        from window144_native import ui, c, f, t, clone, StoppedDisk, task
        from fixture1 import library

        meta = json.loads(ui.manifest_path12().read_text(encoding="utf-8"))
        profile = "compact-bios" if stage_name == "stage13x" else "compact"
        base = json.loads((stage / profile / "results.json").read_text(encoding="utf-8"))
        assert base["passed"] and base["build_id"] == meta["build_id"]
        home = Path(os.environ["LOCALAPPDATA"])
        source = home / f"EngineOS/Tests/M6/m141-{stage_name}-{profile}" / base["owned_fixture"] / "owned.img"
        work, disk, _ = clone(ui, source, f"m14{number}-private-ab")
        package = (home / "EngacerOS/Research/M14/0" / PACKAGE).read_bytes()
        download = "/Users/Owner/Downloads/" + PACKAGE
        template_path = "/Users/Owner/Downloads/unsupported-platform.msi"
        out = stage / ("private-system64" if args.verify_private_system64 else "private-ab")
        if args.verify_private_environment:
            out = stage / "private-environment"
        out.mkdir(parents=True, exist_ok=True)
        c.OUT = out
        disk_lib = library(["remove"] if args.verify_request_resolution else [])
        report = {"passed": False, "build_id": meta["build_id"],
                  "source_commit": meta["source_commit"], "owned_fixture": work.name,
                  "markers": [], "backing": {}}

        def start(name, *, online=False):
            extra = ["-cpu", "max,x2apic=off", "-rtc", "base=utc,clock=host",
                     "-netdev", "user,id=dependency", "-device", "e1000,netdev=dependency"] if online else []
            boot = ui.guest(work / name, disk, media="installed", ready="M7_DESKTOP_READY",
                            ram=512 if online else 128, extra=extra)
            ui.s.normal_boot(boot)
            return boot

        def front(g):
            pointer = ui.Pointer(g)
            pointer.drain()
            c.key(g, "esc")
            t.close_all(g, pointer)
            t.launch(g, pointer, "windows apps", 19)
            return pointer

        def choose_file(g, pointer, path):
            row = f.entries(g)[path]["index"]
            for _ in range(128):
                if any(control[5] == 55000 + row for control in f.controls(g)):
                    pointer.desktop(55000 + row, True)
                    return
                pointer.desktop(54023, True)
            raise AssertionError("File missing from the picker: " + path)

        def choose_installer(g, pointer, path, command=12013):
            pointer.desktop(command, True)
            assert c.flag(g, "picker12") == 9
            pointer.desktop(54019, True)
            c.key(g, "ctrl", "a")
            c.type_text(g, "/Users/Owner/Downloads")
            c.key(g, "ret")
            pointer.drain()
            choose_file(g, pointer, path)
            pointer.desktop(54011, True)

        try:
            volume = StoppedDisk(disk, disk_lib)
            try:
                volume.put(download, package)
                if args.reject_msi_template:
                    template_fixture = args.reject_msi_template.read_bytes()
                    volume.put(template_path, template_fixture)
            finally:
                volume.close()

            if args.reject_msi_template:
                with start("reject-msi-template") as g:
                    p = front(g)
                    choose_installer(g, p, template_path)
                    before = f.entries(g)
                    at = len(g.log())
                    p.desktop(12000, True, settle=False)
                    g.wait("M8_JOB_FAILED", at, 90)
                    info, _ = ui.symbol("info8", installed=True)
                    raw = ui.memory(g, info, 496)
                    assert struct.unpack_from("<I", raw)[0] == 3
                    message = raw[304:].split(b"\0", 1)[0].decode()
                    assert message == "Choose an MSI installer for Windows x64.", message
                    assert f.entries(g) == before
                report["non_x64_msi_review_refused"] = {
                    "message": message, "fixture_sha256": hashlib.sha256(template_fixture).hexdigest(),
                    "disk_entries_unchanged": True,
                }

            with start("install") as g:
                p = front(g)
                p.desktop(12001, True)
                task(g, p, 12003, timeout=600)
                assert A + "/product.bin" in f.entries(g)
                choose_installer(g, p, download)
                assert "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" in task(g, p, 12000)
                p.desktop(12001, True)
                task(g, p, 12003, timeout=600)
                assert B + "/product.bin" in f.entries(g)

            fixtures = build(versioned=args.verify_private_system64, environment=args.verify_private_environment)
            native = (fixtures / "isolation.exe").read_bytes()
            volume = StoppedDisk(disk, disk_lib)
            try:
                volume.put("/Users/Owner/Downloads/bundle-test.dll", (fixtures / "A" / "bundle-test.dll").read_bytes())
                for root, marker, image in [(A, "A", "7z.exe"), (B, "B", "isolation.exe")]:
                    for part in ["/System", "/System/System32"]:
                        path = (root + part).encode()
                        assert volume.lib.v6_mkdir(ctypes.byref(volume.volume), path) == 0
                    volume.put(root + "/" + image, native)
                    volume.put(root + DLL, (fixtures / marker / "bundle-test.dll").read_bytes())
                    if args.verify_private_system64:
                        volume.put(root + "/" + image + ".deps", b"x64 1.2.3.4 bundle-test.dll\n")
            finally:
                volume.close()

            for index in range(2):
                with start("observe-" + str(index)) as g:
                    p = front(g)
                    output_a = task(g, p, 12005)
                    assert "M1410_PRIVATE_APP_A_PASS" in output_a
                    report["markers"].append("A")
                    p.desktop(12208, True)
                    entries = f.entries(g)
                    roots = sorted((A, B), key=lambda root: entries[root]["index"])
                    p.desktop(12200 + roots.index(B), True)
                    p.desktop(12301, True)
                    choose_file(g, p, B + "/isolation.exe")
                    output_b = task(g, p, 54011)
                    assert "M1410_PRIVATE_APP_B_PASS" in output_b
                    report["markers"].append("B")
                    if args.verify_private_environment:
                        marker = "M1412_APP_ENVIRONMENT_PERSISTED"
                        assert (marker in output_a) == (index == 1) and (marker in output_b) == (index == 1)
                    (out / ("serial-" + str(index) + ".log")).write_text(g.log(), encoding="utf-8")

            if args.verify_private_environment:
                report["owner_local_environment_verified_after_restart"] = True
            if args.verify_private_system64:
                report["owner_local_system32_versions_verified"] = [1, 2, 3, 4]

            owner = hashlib.sha256(b"/Users/Owner").hexdigest()[:32]
            key = hashlib.sha256(b"software\\engacerbundleisolation").hexdigest()[:32]
            value = hashlib.sha256(b"marker").hexdigest()[:32]
            volume = StoppedDisk(disk, disk_lib)
            try:
                records = {e.path.decode(): e for e in volume.volume.entries if e.kind == 1}
                footprint = {}
                extents = []
                for root, marker in [(A, "A"), (B, "B")]:
                    owned = [entry for path, entry in records.items() if path.startswith(root + "/")]
                    blocks = [(entry.size + 4095) // 4096 for entry in owned]
                    footprint[marker] = {
                        "files": len(owned),
                        "logical_bytes": sum(entry.size for entry in owned),
                        "allocated_bytes": sum(blocks) * 4096,
                    }
                    extents.extend((entry.first, entry.first + count) for entry, count in zip(owned, blocks) if count)
                    registry_key = root + "/.Engacer/Registry/" + owner + "/k" + key
                    registry_value = (registry_key + "." + value[:29] if registry_key in records
                                      else registry_key + "/v" + value)
                    paths = [root + DLL, root + "/.Engacer/Temp/" + owner + "/bundle-test.bin", registry_value]
                    contents = []
                    for path in paths:
                        entry = records[path]
                        assert volume.lib.v6_verify(ctypes.byref(volume.volume), entry.path) == 0
                        volume.file.seek(volume.offset + entry.first * 4096)
                        contents.append(volume.file.read(entry.size))
                    assert contents[0] == (fixtures / marker / "bundle-test.dll").read_bytes()
                    assert contents[1] == contents[2][-4:] == struct.pack("<I", ord(marker))
                    report["backing"][marker] = {"paths": paths, "first_blocks": [records[p].first for p in paths],
                                                 "dll_sha256": hashlib.sha256(contents[0]).hexdigest()}
                blocks = [block for result in report["backing"].values() for block in result["first_blocks"]]
                assert len(set(blocks)) == len(blocks)
                extents.sort()
                assert all(left[1] <= right[0] for left, right in zip(extents, extents[1:]))
                report["bundle_footprint"] = footprint
            finally:
                volume.close()
            if args.verify_private_system64:
                volume = StoppedDisk(disk, disk_lib)
                try:
                    image = (fixtures / "A" / "bundle-test.dll").read_bytes()
                    private_system = A + "/System/System32"
                    for folder, branch in ((A, "local-branch.dll"), (private_system, "system-branch.dll")):
                        volume.put(folder + "/" + branch, image)
                        volume.put(folder + "/" + branch + ".deps", b"x64 1.2.3.4 shared-branch.dll\n")
                        volume.put(folder + "/shared-branch.dll", image)
                    volume.put(A + "/7z.exe.deps", b"x64 1.2.3.4 local-branch.dll\nx64 1.2.3.4 system-branch.dll\n")
                finally:
                    volume.close()
                with start("dependency-conflict") as g:
                    p = front(g)
                    at = len(g.log())
                    p.desktop(12005, True, settle=False)
                    g.wait("M8_JOB_FAILED", at, 90)
                    info, _ = ui.symbol("info8", installed=True)
                    output = ui.memory(g, info + 496, 16384).split(b"\0", 1)[0].decode()
                    assert "image=7z.exe error=14001" in output, output
                    assert "App dependency request:" not in output, output
                    assert A + "/.Engacer/DependencyRequest.bin" not in f.entries(g)
                report["conflicting_same_architecture_paths_refused"] = True

            if number == 12:
                missing = "bundle-test.dll" if args.verify_request_resolution else "AbsentDependency.dll"
                record = A + "/.Engacer/DependencyRequest.bin"
                volume = StoppedDisk(disk, disk_lib)
                try:
                    volume.put(A + "/7z.exe.deps", f"x64 1.2.3.4 {missing}\n".encode("ascii"))
                    if args.verify_request_resolution:
                        assert disk_lib.v6_remove(ctypes.byref(volume.volume), (A + DLL).encode()) == 0
                finally:
                    volume.close()
                with start("dependency-request") as g:
                    p = front(g)
                    at = len(g.log())
                    p.desktop(12005, True, settle=False)
                    g.wait("M8_JOB_FAILED", at, 60)
                    info, size = ui.symbol("info8", installed=True)
                    layout = struct.Struct("<96s6I39s65sQQ")
                    raw = ui.memory(g, info + size - layout.size, layout.size)
                    component, machine, *fields = layout.unpack(raw)
                    version = fields[:4]
                    error, app_id, owner_id, generation, reserved = fields[4:]
                    assert component.rstrip(b"\0").decode() == missing
                    assert machine == 0x8664 and version == [1, 2, 3, 4] and error == 126
                    assert app_id.rstrip(b"\0").decode() == A.rsplit("/", 1)[1]
                    assert generation > 0 and reserved == 0
                    expected_owner = hashlib.sha256(
                        b"/Users/Owner\0" + app_id + struct.pack("<Q", generation)).hexdigest()
                    assert owner_id.rstrip(b"\0").decode() == expected_owner
                    report["dependency_request"] = {
                        "app_id": app_id.rstrip(b"\0").decode(),
                        "generation": generation, "component": missing,
                        "machine": machine, "version": version, "error": error,
                    }
                with start("dependency-cold") as g:
                    p = front(g)
                    entries = f.entries(g)
                    roots = sorted((A, B), key=lambda root: entries[root]["index"])
                    for root in (B, A):
                        p.desktop(12208, True)
                        p.desktop(12200 + roots.index(root), True)
                        notice = f.app(g)["notice"]
                        if root == B:
                            assert not notice, notice
                        else:
                            assert notice == f"Saved dependency request: {missing} (x64 1.2.3.4)", notice
                    report["dependency_request"]["restored_after_cold_boot"] = True
                    report["dependency_request"]["absent_for_neighbor"] = True
                    if args.verify_request_assistance:
                        before = f.entries(g)
                        choose_installer(g, p, download, command=12308)
                        assert "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" in task(g, p, 12000)
                        p.desktop(12001, True)
                        at = len(g.log())
                        p.desktop(12003, True, settle=False)
                        g.wait("M8_JOB_FAILED", at, 120)
                        p.drain()
                        info, _ = ui.symbol("info8", installed=True)
                        message = ui.memory(g, info + 304, 192).split(b"\0", 1)[0].decode()
                        assert "matching the requested dependency and version" in message, message
                        assert f.entries(g) == before
                        report["dependency_request"]["unrelated_installer_rejected"] = True
                    if args.verify_request_removal:
                        assert record in f.entries(g)
                        p.desktop(12002, True)
                        task(g, p, 12003, timeout=600)
                        assert record not in f.entries(g)
                        p.desktop(12208, True)
                        p.desktop(12200, True)
                        p.desktop(12301, True)
                        choose_file(g, p, B + "/isolation.exe")
                        assert "M1410_PRIVATE_APP_B_PASS" in task(g, p, 54011)
                        report["dependency_request"]["removed_with_app"] = True
            if args.verify_request_resolution:
                def replace_runtime(marker):
                    volume = StoppedDisk(disk, disk_lib)
                    try:
                        volume.put(A + DLL, (fixtures / marker / "bundle-test.dll").read_bytes())
                    finally:
                        volume.close()

                replace_runtime("B")
                with start("dependency-wrong-behavior") as g:
                    p = front(g)
                    at = len(g.log())
                    p.desktop(12005, True, settle=False)
                    g.wait("M8_JOB_FAILED", at, 90)
                    address, _ = ui.symbol("info8", installed=True)
                    status = struct.unpack_from("<I", ui.memory(g, address + 8, 4))[0]
                    assert status == 67, status
                    assert record in f.entries(g)
                replace_runtime("A")
                with start("dependency-resolved") as g:
                    p = front(g)
                    assert "M1410_PRIVATE_APP_A_PASS" in task(g, p, 12005)
                    assert record not in f.entries(g)
                with start("dependency-resolved-cold") as g:
                    p = front(g)
                    assert record not in f.entries(g)
                    p.desktop(12208, True)
                    entries = f.entries(g)
                    owner_row = sorted((A, B), key=lambda root: entries[root]["index"]).index(A)
                    p.desktop(12200 + owner_row, True)
                    assert not f.app(g)["notice"]
                report["dependency_request"]["kept_after_failed_activation"] = True
                report["dependency_request"]["cleared_after_verified_activation"] = True
                report["dependency_request"]["cleared_after_cold_boot"] = True

            if args.verify_request_assistance:
                from msi_environment1412_fixture import build as build_msi, build_probe

                installer = build_msi(out / "assisted-private-runtime.msi", dependency=True)
                probe = build_probe(out, library=True, library_only=args.install_original_download)
                executable = B + "/assisted-runtime.exe"
                dependency_download = "/Users/Owner/Downloads/" + installer.name
                peer_record = B + "/.Engacer/DependencyRequest.bin"
                volume = StoppedDisk(disk, disk_lib)
                try:
                    volume.put(dependency_download, installer.read_bytes())
                    volume.put(executable, probe.read_bytes())
                    volume.put(executable + ".deps", b"x64 26.6.0.0 7z.dll\n")
                finally:
                    volume.close()

                def select_peer(g, pointer):
                    pointer.desktop(12208, True)
                    entries = f.entries(g)
                    roots = sorted((A, B), key=lambda root: entries[root]["index"])
                    pointer.desktop(12200 + roots.index(B), True)

                def choose_probe(g, pointer):
                    pointer.desktop(12301, True)
                    choose_file(g, pointer, executable)

                with start("assistance-request") as g:
                    p = front(g)
                    select_peer(g, p)
                    choose_probe(g, p)
                    at = len(g.log())
                    p.desktop(54011, True, settle=False)
                    g.wait("M8_JOB_FAILED", at, 120)
                    p.drain()
                    assert peer_record in f.entries(g)
                component = B + "/Dependencies/" + A.rsplit("/", 1)[-1]
                if args.verify_request_download:
                    source_package = json.loads((ROOT / "third_party/7zip/provenance.json").read_bytes())
                    source_package = source_package["files"]["7z2606-x64.msi"]
                    with start("assistance-download", online=True) as g:
                        p = front(g)
                        select_peer(g, p)
                        before = f.entries(g)
                        p.desktop(12309, True)
                        c.key(g, "ctrl", "l")
                        protocol, address = source_package["url"].split(":", 1)
                        c.type_text(g, protocol)
                        c.key(g, "shift", "semicolon")
                        c.type_text(g, address)
                        at = len(g.log())
                        p.desktop(68, True)
                        g.wait("M7_HTTPS_DOWNLOAD_SAVED", at, 90)
                        p.drain()
                        downloaded = set(f.entries(g)) - set(before)
                        assert len(downloaded) == 1
                        package_path = downloaded.pop()
                        assert package_path.startswith("/Users/Owner/Downloads/Dependency")
                        assert package_path.endswith(".msi")
                        c.key(g, "alt", "f4")
                        p.drain()
                        assert "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" in task(g, p, 12000)
                        p.desktop(12001, True)
                        if args.install_original_download:
                            task(g, p, 12003, timeout=600)
                            after = f.entries(g)
                            assert component + "/7z.dll" in after
                            added_links = [path for path in after.keys() - before.keys()
                                           if path.endswith(".lnk")]
                            assert added_links and all(path.startswith(component + "/PrivateShortcuts/")
                                                       for path in added_links)
                            report["dependency_request"]["original_msi_private_shortcuts"] = added_links
                        else:
                            p.desktop(12004, True)
                            assert not any(path.startswith(B + "/Dependencies/") for path in f.entries(g))
                        assert peer_record in f.entries(g)
                    fetched = ui.s.s.document(disk, package_path, 8 * 1024 * 1024)
                    assert hashlib.sha256(fetched).hexdigest() == source_package["sha256"]
                    report["dependency_request"]["downloaded_msi_reviewed_for_owner"] = True
                if not args.install_original_download:
                    with start("assistance-install") as g:
                        p = front(g)
                        select_peer(g, p)
                        assert f.app(g)["notice"] == "Saved dependency request: 7z.dll (x64 26.6.0.0)"
                        choose_installer(g, p, dependency_download, command=12308)
                        assert "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" in task(g, p, 12000)
                        p.desktop(12001, True)
                        task(g, p, 12003, timeout=600)
                        entries = f.entries(g)
                        component = B + "/Dependencies/" + A.rsplit("/", 1)[-1]
                        assert component + "/7z.dll" in entries
                        assert not any(path.startswith(A + "/Dependencies/") for path in entries)
                        assert peer_record in entries
                with start("assistance-activation") as g:
                    p = front(g)
                    select_peer(g, p)
                    choose_probe(g, p)
                    assert "M1412_MSI_PRIVATE_ENVIRONMENT_PASS" in task(g, p, 54011)
                    assert peer_record not in f.entries(g)
                report["dependency_request"]["assisted_dll_installed_and_activated"] = True
                if args.install_original_download:
                    with start("assistance-remove") as g:
                        p = front(g)
                        select_peer(g, p)
                        before = f.entries(g)
                        public_links = {path: value for path, value in before.items()
                                        if path.endswith(".lnk") and not path.startswith(component + "/")}
                        p.desktop(12305, True)
                        p.desktop(12200, True)
                        p.desktop(12002, True)
                        task(g, p, 12003, timeout=600)
                        after = f.entries(g)
                        assert not any(path == component or path.startswith(component + "/") for path in after)
                        assert {path: after[path] for path in public_links} == public_links
                    with start("assistance-remove-cold") as g:
                        p = front(g)
                        assert "M1410_PRIVATE_APP_A_PASS" in task(g, p, 12005)
                        assert {path: f.entries(g)[path] for path in public_links} == public_links
                    report["dependency_request"]["original_msi_private_shortcuts_removed"] = True

            report["passed"] = True
        except Exception:
            report["error"] = ui.q.clean(traceback.format_exc())
            raise
        finally:
            (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
            print(json.dumps(report, indent=2), flush=True)
    finally:
        sys.meta_path.remove(loader)


if __name__ == "__main__":
    main()
