"""Verify EH3 parser against compiler-generated PE unwind tables."""
import argparse
import ctypes
import hashlib
import json
import re
import struct
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("library", type=Path)
    parser.add_argument("--link-map", type=Path)
    args = parser.parse_args()
    pe = args.executable.read_bytes()
    header = struct.unpack_from("<I", pe, 60)[0]
    opt = header + 24
    image_size, header_size = struct.unpack_from("<II", pe, opt + 56)
    image = bytearray(image_size)
    image[:header_size] = pe[:header_size]
    sections, = struct.unpack_from("<H", pe, header + 6)
    optional_size, = struct.unpack_from("<H", pe, header + 20)
    for index in range(sections):
        section = opt + optional_size + index * 40
        rva, size, offset = struct.unpack_from("<III", pe, section + 12)
        image[rva:rva + size] = pe[offset:offset + size]
    exception_rva, exception_size = struct.unpack_from("<II", pe, opt + 112 + 3 * 8)
    tables = set()
    for offset in range(exception_rva, exception_rva + exception_size, 12):
        _, _, unwind = struct.unpack_from("<III", image, offset)
        flags = image[unwind] >> 3
        if flags & 3:
            unwind_count = image[unwind + 2]
            table, = struct.unpack_from("<I", image, unwind + 8 + ((unwind_count + 1) & ~1) * 2)
            tables.add(table)

    library = ctypes.CDLL(str(args.library.resolve()))
    check = library.inspect_eh3
    check.argtypes = [ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32,
                      ctypes.POINTER(ctypes.c_uint32)]
    check.restype = ctypes.c_int
    buffer = (ctypes.c_uint8 * image_size).from_buffer(image)

    def inspect(rva):
        observed = (ctypes.c_uint32 * 3)()
        return bool(check(buffer, image_size, rva, observed)), tuple(observed)

    valid = [inspect(rva) for rva in sorted(tables)]
    if sorted(valid) != [(True, (0, 0, 1)), (True, (2, 3, 0))]:
        raise RuntimeError(f"Unexpected compiler fixture metadata: {valid}")
    rejected = 0
    for rva in tables:
        unwind, = struct.unpack_from("<I", image, rva + 8)
        ip_map, = struct.unpack_from("<I", image, rva + 24)
        for offset, value in ((rva, 0), (rva + 4, 0xffffffff), (unwind, 0), (ip_map, image_size)):
            previous, = struct.unpack_from("<I", image, offset)
            struct.pack_into("<I", image, offset, value)
            if inspect(rva)[0]:
                raise RuntimeError(f"Accepted invalid metadata at RVA {offset:#x}")
            struct.pack_into("<I", image, offset, previous)
            rejected += 1
    report = {"executable_sha256": hashlib.sha256(pe).hexdigest(),
              "parser_library_sha256": hashlib.sha256(args.library.read_bytes()).hexdigest(),
              "table_counts": [counts for _, counts in valid], "rejected_mutations": rejected}
    if args.link_map:
        image_base, = struct.unpack_from("<Q", pe, opt + 24)
        symbols = {name: int(address, 16) - image_base
                   for name, address in re.findall(r"^\s*\d+:\w+\s+(\S+)\s+(\w+)",
                                                   args.link_map.read_text(), re.MULTILINE)}
        throw_rva = symbols["_TI3?AUPayload@@"]
        payload = symbols["??_R0?AUPayload@@@8"]
        right = symbols["??_R0?AURight@@@8"]
        match = library.match_eh3
        match.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32,
                          ctypes.c_uint32, ctypes.c_uint32, ctypes.POINTER(ctypes.c_int32)]
        match.restype = ctypes.c_int
        other = (ctypes.c_uint8 * image_size).from_buffer_copy(image)

        def find(descriptor, qualifiers=8):
            output = (ctypes.c_int32 * 3)()
            return match(buffer, other, image_size, throw_rva, descriptor, qualifiers, output), tuple(output)

        checks = [("complete_object", find(payload), (1, (0, -1, 12))),
                  ("non_primary_base", find(right), (1, (4, -1, 4))),
                  ("catch_all", find(0), (1, (0, -1, 12)))]
        other[right + 16] ^= 1
        checks.append(("different_type", find(right), (0, (0, 0, 0))))
        other[right + 16] ^= 1
        struct.pack_into("<I", image, throw_rva, 1)
        checks.append(("qualification_mismatch", find(right), (0, (0, 0, 0))))
        checks.append(("qualification_match", find(right, 9), (1, (4, -1, 4))))
        struct.pack_into("<I", image, throw_rva + 12, image_size)
        checks.append(("invalid_throw_table", find(right), (-1, (0, 0, 0))))
        for name, actual, expected in checks:
            if actual != expected:
                raise RuntimeError(f"{name}: expected {expected}, got {actual}")
        report["type_matching_checks"] = {name: result for name, result, _ in checks}
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
