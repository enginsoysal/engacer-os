"""Verify numbered boot checkpoints and one original MSI on the exact 2612.13 media."""
from collections import Counter
import hashlib
import json
import os
import re
import struct

os.environ.setdefault("ENGACER12_IMAGE", "EngacerOS-M14R261213")

from dll261205_qemu import A, ROOT, StoppedDisk, desktop, files, front, install_system, library, task, ui
from recovery261212_qemu import handoff

MSI = "7z2606-x64.msi"
REGISTRY = A + "/.Engacer/Registry/"
DOCUMENT = "/Users/Owner/Documents/Welcome.txt"


def sha(data):
    return hashlib.sha256(data).hexdigest()


def checkpoints(log, final):
    seen = re.findall(r"^UEFI_BOOT_STEP (\d\d) - (.+)$", log, re.MULTILINE)
    assert [int(number) for number, _ in seen] == list(range(1, 12)), seen
    assert seen[-1][1] == final, seen[-1]
    return [f"{number} - {label}" for number, label in seen]


def entries(disk):
    volume = StoppedDisk(disk, library())
    try:
        return {entry.path.decode() for entry in volume.volume.entries if entry.kind == 1}
    finally:
        volume.close()


def records(journal):
    at = 1024
    while at < len(journal):
        kind, length = struct.unpack_from("<II", journal, at)
        assert length >= 8 and at + length <= len(journal)
        yield kind, journal[at + 8:at + length]
        at += length
    assert at == len(journal)


def text(data):
    return data.split(b"\0", 1)[0].decode("utf-8")


def registry_effect(record):
    root, view, kind, _, size, _, key_size, name_size, prior, _ = struct.unpack_from("<10I", record)
    assert not prior and view in (32, 64)
    key = text(record[40:40 + key_size]).lower()
    name = text(record[40 + key_size:40 + key_size + name_size]).lower()
    owner = "/Users/Owner" if root == 1 else f"/Machine/{view}"
    start = 40 + key_size + name_size
    return owner, key, name, kind, record[start:start + size]


def registry_bytes(data):
    magic, kind, size = struct.unpack_from("<QII", data)
    assert magic == 0x315652454734314D and len(data) == 1552 + size
    return text(data[16:272]), text(data[272:1040]), text(data[1040:1296]), kind, data[1552:]


def verify_values(expected, actual):
    if expected != actual:
        raise ValueError("Persisted app-private registry effects differ from the journal")


def main():
    manifest = json.loads(ui.manifest_path12().read_text())
    iso_sha = sha(ui.iso_path12().read_bytes())
    usb = ROOT / "dist" / (ui.IMAGE12 + "-usb.img")
    usb_sha = sha(usb.read_bytes())
    assert manifest["artifacts"][ui.IMAGE12 + ".iso"]["sha256"] == iso_sha
    assert manifest["artifacts"][usb.name]["sha256"] == usb_sha
    work = ui.q.new_work("m2612-13-ownership")
    disk = ui.q.sparse_disk(work / "owned.img", 2 * 1024**3)
    out = ROOT / "build/m14-native/2612-13" / ui.IMAGE12
    out.mkdir(parents=True, exist_ok=True)
    package = ROOT / "third_party/7zip" / MSI
    reference = json.loads((ROOT / "evidence/M14/7/development/cab-host-initial.json").read_text())
    expected = next(row for row in reference["originals"] if row["package_sha256"] == sha(package.read_bytes()))
    result = dict(passed=False, build_id=manifest["build_id"], source_commit=manifest["source_commit"],
                  iso_sha256=iso_sha, usb_sha256=usb_sha, app_id=A.rsplit("/", 1)[-1],
                  package_sha256=expected["package_sha256"])
    document = ui.s.s.document

    try:
        target = ui.q.sparse_disk(work / "usb-target.img", 2 * 1024**3)
        usb_guest = ui.guest(work / "usb", target, media="usb", ready="M6_WIZARD_READY", ram=5120)
        usb_guest.args[usb_guest.args.index("-machine")+1] += ",max-ram-below-4g=512M"
        with usb_guest:
            log = usb_guest.log()
            result["usb_handoff"] = handoff(log)
            assert result["usb_handoff"]["image_above_4g"]
            result["usb_checkpoints"] = checkpoints(log, "Opening setup")
        (out / "usb.log").write_text(usb_guest.log(), encoding="utf-8")

        install_system(work, disk, out)
        # ISO install chains to the installed loader. Check the first startup only.
        log = (out / "install.log").read_text()
        result["iso_checkpoints"] = checkpoints(log.split("M6_WIZARD_READY", 1)[0], "Opening setup")
        before = entries(disk)
        assert not any(path.startswith(A + "/") for path in before)
        user_sha = sha(document(disk, DOCUMENT))

        guest = ui.guest(work / "install-7zip", disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(guest)
        try:
            with guest:
                assert "M7_DESKTOP_READY build=" + manifest["build_id"] in guest.log()
                pointer = ui.Pointer(guest)
                front(guest, pointer)
                desktop.close_all(guest, pointer)
                desktop.launch(guest, pointer, "files", 1)
                files.visit(guest, pointer, "/Users/Owner/Downloads")
                files.double(guest, pointer, files.item(guest, pointer, MSI))
                assert files.app(guest)["path"] == "/Users/Owner/Downloads/" + MSI
                before_review = files.entries(guest)
                result["review_output"] = task(guest, pointer, 12000)
                assert "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" in result["review_output"]
                assert files.entries(guest) == before_review
                pointer.desktop(12001, True)
                result["install_output"] = task(guest, pointer, 12003, timeout=600)
                after = files.entries(guest)
                assert A + "/product.bin" in after and A + "/.EngacerMSI/transaction.bin" not in after
        finally:
            (out / "install-7zip.log").write_text(guest.log(), encoding="utf-8")

        journal = document(disk, A + "/product.bin", 512 * 1024)
        assert bytes.fromhex(sha(journal[:72] + bytes(32) + journal[104:])) == journal[72:104]
        assert journal[40:72].hex() == expected["package_sha256"]
        assert text(journal[104:144]) == result["app_id"]
        generation = struct.unpack_from("<Q", journal, 920)[0]
        assert generation and document(disk, "/Data/Windows/InstallGenerations/" + result["app_id"], 8) == journal[920:928]
        result["installation_generation"] = generation

        payloads = {}
        expected_values = Counter()
        for kind, body in records(journal):
            if kind == 1:
                length, flags = struct.unpack_from("<QI", body, 288)
                if flags == 1:
                    path = A + "/" + text(body[:256])
                    assert path not in payloads
                    content = document(disk, path, 32 * 1024 * 1024)
                    assert len(content) == length and sha(content) == body[256:288].hex()
                    payloads[path] = sha(content)
            elif kind == 2:
                expected_values[registry_effect(body)] += 1
        assert Counter(payloads.values()) == Counter(expected["all_file_sha256"].values())
        result["payload_sha256"] = payloads

        def verify_disk():
            current = entries(disk)
            private = {}
            for path in sorted(current):
                if path.startswith(REGISTRY):
                    content = document(disk, path, 4096)
                    if content.startswith(b"M14GERV1"):
                        private[path] = registry_bytes(content)
                    else:
                        assert content.startswith(b"M14GERK1"), path
            observed_values = Counter(private.values())
            assert sum(expected_values.values()) == 16
            verify_values(expected_values, observed_values)
            assert not [path for path in current - before if "/Registry/" in path and not path.startswith(REGISTRY)]
            assert sha(document(disk, DOCUMENT)) == user_sha
            for path, digest in payloads.items():
                assert sha(document(disk, path, 32 * 1024 * 1024)) == digest
            return observed_values, list(private)

        observed, paths = verify_disk()
        result["private_value_paths"] = paths
        wrong = expected_values.copy()
        value = next(iter(wrong))
        wrong[value] -= 1
        wrong[(*value[:-1], value[-1] + b"bad")] += 1
        try:
            verify_values(wrong, observed)
        except ValueError as error:
            result["negative_registry_control"] = str(error)
        else:
            raise AssertionError("Wrong registry data was accepted")

        cold = ui.guest(work / "cold", disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
        ui.s.normal_boot(cold)
        with cold:
            result["cold_checkpoints"] = checkpoints(cold.log(), "Opening your installed system")
        (out / "cold.log").write_text(cold.log(), encoding="utf-8")
        verify_disk()
        result["passed"] = True
    finally:
        (out / "results.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
