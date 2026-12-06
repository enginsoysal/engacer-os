"""Compare all software raster pixels with Windows D3D9 backbuffer readback."""
import argparse
import ctypes
import hashlib
import json
import struct
import subprocess
from pathlib import Path


def bits(value):
    return struct.unpack("<I", struct.pack("<f", value))[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("windows_reference", type=Path)
    parser.add_argument("raster_library", type=Path)
    args = parser.parse_args()
    reference = subprocess.run([args.windows_reference.resolve()], capture_output=True, check=True, timeout=30)
    width = height = 64
    pixels_per_frame = width * height
    if len(reference.stdout) != 2 * pixels_per_frame * 4 or b"M14_D3D9_PIXELS_PASS" not in reference.stderr:
        raise RuntimeError("The reference did not read back both frames")
    draw = ctypes.CDLL(str(args.raster_library.resolve())).draw
    draw.argtypes = [ctypes.POINTER(ctypes.c_uint32), ctypes.c_uint, ctypes.c_uint,
                     ctypes.POINTER(ctypes.c_uint32), ctypes.c_uint]
    draw.restype = ctypes.c_int
    for frame, (background, foreground) in enumerate(((0x1497ad, 0xe49b23), (0xe71c29, 0x6be8f9))):
        x = frame * 24
        vertices = (ctypes.c_uint32 * 9)(
            bits(x + 6), bits(6), foreground,
            bits(x + 30), bits(6), foreground,
            bits(x + 6), bits(30), foreground,
        )
        guarded = (ctypes.c_uint32 * (pixels_per_frame + 1))(*([background] * pixels_per_frame + [0xCAFED00D]))
        if not draw(guarded, width, height, vertices, 1) or guarded[-1] != 0xCAFED00D:
            raise RuntimeError("Rasterizer failed the target and guard bounds")
        expected = struct.unpack_from(f"<{pixels_per_frame}I", reference.stdout, frame * pixels_per_frame * 4)
        differences = [(index % width, index // width)
                       for index, (actual, wanted) in enumerate(zip(guarded, expected))
                       if actual != wanted & 0xFFFFFF]
        if differences:
            raise RuntimeError(f"Frame {frame} differs at {len(differences)} pixels, first {differences[:8]}")
        vertices[2] = vertices[5] = vertices[8] = foreground ^ 0xFFFFFF
        if not draw(guarded, width, height, vertices, 2):
            raise RuntimeError("Valid culled primitive was rejected")
        if any(actual != wanted & 0xFFFFFF for actual, wanted in zip(guarded, expected)):
            raise RuntimeError("Culled primitive changed pixels")
        vertices[0] = 0x7FC00000
        if draw(guarded, width, height, vertices, 1):
            raise RuntimeError("Nonfinite coordinates were accepted")
    print(json.dumps({"reference_sha256": hashlib.sha256(args.windows_reference.read_bytes()).hexdigest(),
                      "raster_host_sha256": hashlib.sha256(args.raster_library.read_bytes()).hexdigest(),
                      "reference_rgbx_sha256": hashlib.sha256(reference.stdout).hexdigest(),
                      "compared_pixels": 2 * pixels_per_frame, "differing_rgb_pixels": 0,
                      "cull_and_nonfinite_controls": 4}, indent=2))


if __name__ == "__main__":
    main()
