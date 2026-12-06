"""Generate binary32 reference vectors from the independently installed MSVCRT."""
import argparse
import ctypes
import random
import struct
from pathlib import Path


def bits(value):
    return struct.unpack("<I", struct.pack("<f", value))[0]


def from_bits(value):
    return struct.unpack("<f", struct.pack("<I", value))[0]


def generate(path):
    library = ctypes.CDLL("msvcrt")
    sin, cos, acos, atan2 = (getattr(library, name) for name in ("sinf", "cosf", "acosf", "atan2f"))
    for function, arity in ((sin, 1), (cos, 1), (acos, 1), (atan2, 2)):
        function.argtypes = [ctypes.c_float] * arity
        function.restype = ctypes.c_float
    random_input = random.Random(0x14A13C0)
    angles = [0, 0x80000000, 1, 0x80000001, 0x00800000, 0x80800000,
              0x3FC90FDB, 0xBFC90FDB, 0x7F7FFFFF, 0xFF7FFFFF]
    while len(angles) < 128:
        angle = random_input.getrandbits(32)
        if angle & 0x7F800000 != 0x7F800000:
            angles.append(angle)
    rows = []
    for index, angle in enumerate(angles):
        x = from_bits(angle)
        y = from_bits(angles[-index - 1])
        unit = from_bits(bits(random_input.uniform(-1, 1)))
        if index < 3:
            unit = (-1.0, 0.0, 1.0)[index]
        fields = (angle, bits(y), bits(unit), bits(sin(x)), bits(cos(x)),
                  bits(acos(unit)), bits(atan2(x, y)))
        rows.append("    {" + ", ".join(f"0x{field:08x}u" for field in fields) + "},")
    path.write_bytes(("\n".join(rows) + "\n").encode("ascii"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    generate(parser.parse_args().output)
