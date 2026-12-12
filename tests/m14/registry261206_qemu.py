"""Verify app-private x64 registry persistence from the exact release ISO."""
import hashlib
import json
import secrets

from dll261205_qemu import A, B, ROOT, StoppedDisk, build, choose_file, files, front, install_pair, library, task, ui


def main():
    manifest = json.loads(ui.manifest_path12().read_text())
    iso_sha = hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
    assert manifest["artifacts"][ui.IMAGE12 + ".iso"]["sha256"] == iso_sha
    out = ROOT / "build/m14-native/2612-06" / ui.IMAGE12
    out.mkdir(parents=True, exist_ok=True)
    work = ui.q.new_work("m2612-06-registry")
    disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    values = {A: secrets.randbits(32)}
    values[B] = values[A] ^ 0x80000000
    result = dict(passed=False, build_id=manifest["build_id"], source_commit=manifest["source_commit"],
                  iso_sha256=iso_sha, key=r"HKCU\Software\EngacerRegistryRevision",
                  value_name="SharedValue", expected_dwords=values, observations=[])

    try:
        install_pair(work, disk, out, manifest["build_id"])
        volume = StoppedDisk(disk, library())
        try:
            def stage(root, mode, wanted):
                flags = [f"-DEXPECT_VALUE={wanted}u"]
                if mode == "write":
                    flags.append("-DWRITE_VALUE")
                target = work / (root.rsplit("/", 1)[1] + "-" + mode)
                probe = build(target, source=ROOT / "tests/m14/registry261206_probe.c",
                              extra_flags=flags, registry_exports=("RegOpenKeyExW", "RegCloseKey"))
                volume.put(f"{root}/registry-{mode}.exe", probe.read_bytes())

            for root, value in values.items():
                stage(root, "write", value)
                stage(root, "read", value)
            stage(A, "wrong", values[B])
        finally:
            volume.close()

        def run(phase, cases):
            boot = ui.guest(work / phase, disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
            ui.s.normal_boot(boot)
            try:
                with boot as guest:
                    assert "M7_DESKTOP_READY build=" + manifest["build_id"] in guest.log()
                    pointer = ui.Pointer(guest)
                    for root, mode in cases:
                        front(guest, pointer)
                        pointer.desktop(12208, True)
                        entries = files.entries(guest)
                        roots = sorted((A, B), key=lambda path: entries[path]["index"])
                        pointer.desktop(12200 + roots.index(root), True)
                        pointer.desktop(12301, True)
                        choose_file(guest, pointer, f"{root}/registry-{mode}.exe")
                        start = len(guest.log())
                        marker = f"M261206_REG_DWORD={values[root]:08x}"
                        if mode == "wrong":
                            try:
                                task(guest, pointer, 54011)
                            except AssertionError as error:
                                output = str(error)
                                exits = [line for line in guest.log()[start:].splitlines() if "M142_ROOT_EXIT" in line]
                                assert len(exits) == 1 and exits[0].endswith("code=0x000000000000004f"), exits
                                exit_code = 79
                            else:
                                raise AssertionError("Wrong DWORD expectation unexpectedly passed")
                        else:
                            output = task(guest, pointer, 54011)
                            exit_code = 0
                        assert marker in output, output
                        result["observations"].append(dict(phase=phase, app=root, mode=mode,
                                                           exit_code=exit_code, output=output))
            finally:
                (out / (phase + ".log")).write_text(boot.log(), encoding="utf-8")

        run("write-and-reread", [(A, "write"), (B, "write"), (A, "read"), (B, "read")])
        run("cold-boot-read-only", [(B, "read"), (A, "read"), (A, "wrong")])
        result["passed"] = True
    finally:
        (out / "results.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
