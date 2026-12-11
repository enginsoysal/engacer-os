"""Exercise production format readback with an in-memory disk losing writes."""
import ctypes
import hashlib
import json

from disk import Disk, Plan, ROOT, State, compile_library, v


class AcknowledgesLostWrite(Disk):
    def __init__(self, sector, signature_offset, signature):
        super().__init__()
        self.sector = sector
        self.signature_offset = signature_offset
        self.signature = signature
        self.lost = 0

    def _write(self, context, lba, buffer, size):
        if lba == self.sector and size == 512:
            raw = ctypes.string_at(buffer, size)
            at = self.signature_offset
            if raw[at:at + len(self.signature)] == self.signature:
                self.lost += 1
                return 0
        return super()._write(context, lba, buffer, size)


def apply(library, disk, operation, size_mib=0):
    state = State()
    plan = Plan()
    workspace = v.Volume()
    if library.d71_scan(ctypes.byref(disk.device), ctypes.byref(state)):
        raise RuntimeError("Cannot scan the in-memory disk")
    nonce = bytes([operation]) * 16
    status = library.d71_prepare(ctypes.byref(disk.device), ctypes.byref(state), operation, 0,
                                 size_mib, b"Audit Data", nonce, ctypes.byref(plan))
    if status:
        raise RuntimeError(f"Cannot prepare operation {operation}: {status}")
    status = library.d71_apply(ctypes.byref(disk.device), ctypes.byref(state),
                               ctypes.byref(plan), ctypes.byref(workspace))
    if disk.errors:
        raise RuntimeError(disk.errors)
    return status


def main():
    library = compile_library()
    first = 2048
    cases = (
        ("primary boot sector", 0, 82, b"FAT32   "),
        ("backup boot sector", 6, 82, b"FAT32   "),
        ("primary FSInfo", 1, 0, b"RRaA"),
        ("backup FSInfo", 7, 0, b"RRaA"),
        ("first FAT reserved entries", 32, 0, bytes.fromhex("f8ffff0f")),
    )
    ordinary = Disk()
    if any(apply(library, ordinary, op, size) for op, size in ((2, 0), (3, 64), (5, 0))):
        raise AssertionError("An in-memory disk without faults could not be formatted")

    results = []
    for name, offset, signature_offset, signature in cases:
        address = first + offset
        at = signature_offset
        if ordinary.raw(address)[at:at + len(signature)] != signature:
            raise AssertionError(f"Successful format did not write the {name}")
        trial = AcknowledgesLostWrite(address, at, signature)
        if apply(library, trial, 2) or apply(library, trial, 3, 64):
            raise AssertionError(f"Cannot create the fixture for {name}")
        status = apply(library, trial, 5)
        if trial.lost != 1 or status != 1 or trial.raw(address)[at:at + len(signature)] == signature:
            raise AssertionError((name, trial.lost, status))
        results.append(dict(metadata=name, sector=address, acknowledged_lost_writes=trial.lost,
                            filesystem_metadata_present=False, format_status=status))

    source = ROOT / "kernel/install/disk71.c"
    report = dict(passed=True, source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),
                  ordinary_format_passed=True, lost_write_cases=results)
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
