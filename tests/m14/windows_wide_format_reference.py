"""Capture legacy _vsnwprintf results from native Windows x64 MSVCRT."""

import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path
import platform
import random
import struct


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--integer-text-library", type=Path,
                        help="Check the integer and text subset against an older host build")
    parser.add_argument("--formatter-library", type=Path,
                        help="Check the Engacer formatter host build against Windows")
    options = parser.parse_args()
    if os.name != "nt" or platform.machine().lower() not in ("amd64", "x86_64") or ctypes.sizeof(ctypes.c_void_p) != 8:
        raise SystemExit("Run with native x64 Python on Windows")
    library = Path(os.environ["SystemRoot"]) / "System32" / "msvcrt.dll"
    runtime = ctypes.CDLL(str(library))
    format_wide = runtime._vsnwprintf
    format_wide.argtypes = [ctypes.POINTER(ctypes.c_uint16), ctypes.c_size_t,
                            ctypes.c_wchar_p, ctypes.POINTER(ctypes.c_uint64)]
    format_wide.restype = ctypes.c_int
    sentinel = 0xDADA

    implementation = None
    library_path = options.formatter_library or options.integer_text_library
    if library_path:
        implementation = ctypes.CDLL(str(library_path.resolve())).format_wide
        implementation.argtypes = format_wide.argtypes
        implementation.restype = format_wide.restype

    def observe(pattern, count, *values):
        arguments = []
        keepalive = []
        for value in values:
            if isinstance(value, str):
                keepalive.append(ctypes.create_unicode_buffer(value))
                value = ctypes.addressof(keepalive[-1])
            elif isinstance(value, bytes):
                keepalive.append(ctypes.create_string_buffer(value))
                value = ctypes.addressof(keepalive[-1])
            elif isinstance(value, float):
                value = struct.unpack("<Q", struct.pack("<d", value))[0]
            arguments.append(value)
        slots = (ctypes.c_uint64 * len(arguments))(*arguments)
        buffer = (ctypes.c_uint16 * (count + 1))(*([sentinel] * (count + 1)))
        result = format_wide(buffer, count, pattern, slots)
        if buffer[count] != sentinel:
            raise RuntimeError(f"MSVCRT wrote outside the declared buffer for {pattern!r}")
        if implementation and (options.formatter_library or not any(isinstance(v, float) for v in values)):
            actual = (ctypes.c_uint16 * (count + 1))(*([sentinel] * (count + 1)))
            actual_result = implementation(actual, count, pattern, slots)
            if actual_result != result or bytes(actual) != bytes(buffer):
                raise RuntimeError(f"{pattern!r} count={count} values={values!r}: "
                                   f"expected {result}, {bytes(buffer)[:100].hex()}, "
                                   f"got {actual_result}, {bytes(actual)[:100].hex()}")
        return {
            "format": pattern, "count": count,
            "values": [{"bytes_hex": v.hex()} if isinstance(v, bytes) else v for v in values],
            "return": result, "units": bytes(buffer).hex(),
        }

    cases = [observe("abc", count) for count in range(5)]
    cases += [observe("", 0), observe("", 1), observe("%s/%S/%c/%%", 24, "Grüße", b"byte", 0x03A9),
              observe("[%.*s]", 16, 2, "🐈cat"), observe("%p:%I64d", 40, 0x1234, -(1 << 63)),
              observe("%+.4f|%.2e|%.2g", 40, -0.0, 0.125, 1.25)]
    rng = random.Random(1413)
    for _ in range(24):
        cases.append(observe("%+*.*I64d/%#I64X", rng.randrange(48), rng.randrange(-18, 19),
                             rng.randrange(-1, 21), rng.randrange(-(1 << 63), 1 << 63),
                             rng.getrandbits(64)))
    if options.formatter_library:
        for value in (0.0, -0.0, 0.1, 2.5, 9.5, 1.96875, 5e-324, 1.7976931348623157e308):
            for pattern in ("% .0f", "%+020.4e", "%#.12G", "%.17g", "%.25f", "%.13a", "%.0a"):
                cases.append(observe(pattern, 384, value))
        for _ in range(32):
            value = struct.unpack("<d", struct.pack("<Q", rng.getrandbits(64)))[0]
            cases.append(observe("%.*g", rng.randrange(48), rng.randrange(1, 18), value))
    print(json.dumps({"runtime_sha256": hashlib.sha256(library.read_bytes()).hexdigest(),
                      "seed": 1413, "sentinel": sentinel, "cases": cases}, indent=2))


if __name__ == "__main__":
    main()
