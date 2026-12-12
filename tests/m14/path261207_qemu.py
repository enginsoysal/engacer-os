"""Verify native x64 path views, physical backing, and negative controls."""
import argparse
import hashlib
import json
import secrets
import struct
from pathlib import Path

from dll261205_qemu import A, B, ROOT, StoppedDisk, build, choose_file, files, front, install_pair, library, task, ui

LEAF = "revision-path.bin"
PRINCIPAL = hashlib.sha256(b"/Users/Owner").hexdigest()[:32]
VIEWS = {
    "program": ("", 0),
    "system": ("/System/System32", 0x11111111),
    "local": (f"/.Engacer/AppData/{PRINCIPAL}/Local", 0x22222222),
    "roaming": (f"/.Engacer/AppData/{PRINCIPAL}/Roaming", 0x33333333),
    "temp": (f"/.Engacer/Temp/{PRINCIPAL}", 0x44444444),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--installed-fixture", type=Path, help="Reuse a disposable disk from this exact ISO")
    args = parser.parse_args()
    manifest = json.loads(ui.manifest_path12().read_text())
    iso_sha = hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
    assert manifest["artifacts"][ui.IMAGE12 + ".iso"]["sha256"] == iso_sha
    out = ROOT / "build/m14-native/2612-07" / ui.IMAGE12
    out.mkdir(parents=True, exist_ok=True)
    if args.installed_fixture:
        disk = args.installed_fixture.resolve(strict=True)
        work = disk.parent
        assert "M6_INSTALL_PASS" in (out / "install.log").read_text()
        assert "M7_DESKTOP_READY build=" + manifest["build_id"] in (out / "install-apps.log").read_text()
    else:
        work = ui.q.new_work("m2612-07-paths")
        disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    values = {A: secrets.randbits(32)}
    values[B] = values[A] ^ 0x80000000
    result = dict(passed=False, build_id=manifest["build_id"], source_commit=manifest["source_commit"],
                  iso_sha256=iso_sha, observations=[], backing={})
    document = ui.s.s.document

    try:
        if not args.installed_fixture:
            install_pair(work, disk, out, manifest["build_id"])
        aliases = {}
        for root in (A, B):
            record = document(disk, root + "/product.bin", 512 * 1024)
            assert record[:8] == b"ENGMTXN1", record[:8]
            aliases[root] = record[400:656].split(b"\0", 1)[0].decode("utf-8")
            assert aliases[root].startswith("C:\\Program Files\\"), aliases[root]
        assert aliases[A] != aliases[B]
        result["windows_program_roots"] = aliases
        volume = StoppedDisk(disk, library())
        try:
            def stage(root, mode, wanted):
                peer = B if root == A else A
                foreign = aliases[peer] + "\\unused\\..\\" + LEAF
                literal = "L" + json.dumps(foreign, ensure_ascii=False)
                flags = [f"-DEXPECT_VALUE={wanted}u", "-DFOREIGN_PROGRAM=" + literal]
                if mode == "write":
                    flags.append("-DWRITE_VALUES")
                target = work / (root.rsplit("/", 1)[1] + "-" + mode)
                probe = build(target, source=ROOT / "tests/m14/path261207_probe.c", extra_flags=flags,
                              kernel_exports=("GetTempPathW", "CreateHardLinkW"))
                volume.put(f"{root}/paths-{mode}.exe", probe.read_bytes())

            for root, value in values.items():
                volume.mkdir(root + "/System")
                volume.mkdir(root + "/System/System32")
                for view in ("program", "system"):
                    folder, mask = VIEWS[view]
                    volume.put(root + folder + "/" + LEAF, struct.pack("<I", value ^ mask))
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
                        choose_file(guest, pointer, f"{root}/paths-{mode}.exe")
                        start = len(guest.log())
                        try:
                            output = task(guest, pointer, 54011)
                        except AssertionError as error:
                            exits = [line for line in guest.log()[start:].splitlines() if "M142_ROOT_EXIT" in line]
                            if mode != "wrong":
                                raise AssertionError((phase, root, mode, exits, str(error))) from error
                            assert len(exits) == 1 and exits[0].endswith("code=0x000000000000002e"), exits
                            output = exits[0]
                        else:
                            assert mode != "wrong" and "M261207_PATH_VIEWS_VERIFIED" in output, output
                        result["observations"].append(dict(phase=phase, app=root, mode=mode, output=output))
            finally:
                (out / (phase + ".log")).write_text(boot.log(), encoding="utf-8")

        run("native-writes", [(A, "write"), (B, "write")])
        run("disk-only-readback", [(B, "read"), (A, "read"), (A, "wrong")])
        for root, value in values.items():
            for view, (folder, mask) in VIEWS.items():
                path = root + folder + "/" + LEAF
                contents = document(disk, path, 4)
                assert contents == struct.pack("<I", value ^ mask), (view, path, contents)
                result["backing"][path] = dict(view=view, dword=value ^ mask,
                                               sha256=hashlib.sha256(contents).hexdigest())
        result["passed"] = True
    finally:
        (out / "results.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
