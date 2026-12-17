"""Prepare a separate raw VM disk for native first-boot migration. Both inputs stay read-only."""
import argparse
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import zlib

PAGE = 4096
SHIFT = 64


def require(value, message):
    if not value:
        raise ValueError(message)


def read_at(stream, offset, length):
    stream.seek(offset)
    data = stream.read(length)
    require(len(data) == length, "Short read")
    return data


def layout(stream):
    size = os.fstat(stream.fileno()).st_size
    header = bytearray(read_at(stream, 512, 512))
    checksum = struct.unpack_from("<I", header, 16)[0]
    struct.pack_into("<I", header, 16, 0)
    require(header[:8] == b"EFI PART" and zlib.crc32(header[:92]) == checksum, "Invalid GPT")
    require(struct.unpack_from("<QII", header, 72) == (2, 128, 128), "Unexpected GPT layout")
    table = read_at(stream, 1024, 16384)
    require(zlib.crc32(table) == struct.unpack_from("<I", header, 88)[0], "Invalid partitions")
    start, last = struct.unpack_from("<QQ", table, 4 * 128 + 32)
    require(start == 2369536 and start < last < size // 512 - 33 and
            (last + 1 - start) % 8 == 0, "Unsupported desktop data partition")
    return size, start * 512, (last + 1 - start) // 8


def catalog(stream, base, blocks, version):
    slots = {1: 1024, 2: 1536}[version]
    banks = []
    for i in range(2):
        offset = base + i * (PAGE + slots * 280)
        head = read_at(stream, offset, PAGE)
        if not any(head):
            continue
        magic, fmt, width, total, generation, entries, checksum = struct.unpack_from("<8sIIQQII", head)
        require((magic, fmt, width, total, entries) == (b"ENGINEV6", version, 280, blocks, slots)
                and 0 < generation < 2**64 - 2 and
                zlib.crc32(head[:-4]) == int.from_bytes(head[-4:], "little"), "Wrong or damaged volume header")
        table = read_at(stream, offset + PAGE, slots * 280)
        require(zlib.crc32(table) == checksum, "Damaged catalog")
        banks.append((generation, head, table))
    require(banks and len({row[0] for row in banks}) == len(banks), "Missing or ambiguous catalog")
    return max(banks)


def transfer(src, dest, offset, target, length):
    crc = 0
    while length:
        chunk = read_at(src, offset, min(length, 1024 * 1024))
        if chunk.count(0) != len(chunk):
            dest.seek(target)
            dest.write(chunk)
        crc = zlib.crc32(chunk, crc)
        offset += len(chunk)
        target += len(chunk)
        length -= len(chunk)
    return crc


def migrate(source, fresh, output):
    output = Path(output)
    if output.exists():
        raise FileExistsError(output)
    with open(source, "rb") as old, open(fresh, "rb") as boot:
        size, base, blocks = layout(old)
        require(layout(boot) == (size, base, blocks), "Disk geometry mismatch")
        catalog(boot, base, blocks, 2)
        generation, head, table = catalog(old, base, blocks, 1)
        with tempfile.TemporaryDirectory(dir=output.parent) as tmp:
            image = Path(tmp) / "staging.img"
            image.touch(exist_ok=False)
            if os.name == "nt":
                subprocess.run(["fsutil", "sparse", "setflag", str(image)], check=True,
                               stdout=subprocess.DEVNULL, creationflags=subprocess.CREATE_NO_WINDOW)
            with image.open("r+b") as result:
                # Extend without the Windows CRT allocating all intervening bytes.
                result.seek(size - 1)
                result.write(bytes(1))
                transfer(boot, result, 0, 0, base)
                tail = base + blocks * PAGE
                transfer(boot, result, tail, tail, size - tail)
                files = 0
                for _, first, length, checksum, kind in struct.iter_unpack("<256sQQII", table):
                    if kind != 1:
                        continue
                    require(not length or (first >= 160 and
                            (first + SHIFT) * PAGE + length <= blocks * PAGE), "No relocation space")
                    crc = transfer(old, result, base + first * PAGE, base + (first + SHIFT) * PAGE, length)
                    require(crc == checksum, "Source file CRC mismatch")
                    files += 1
                result.seek(base + PAGE)
                result.write(table)
                result.flush()
                os.fsync(result.fileno())
                staged = b"ENGIMP01" + head[8:-4]
                result.seek(base)
                result.write(staged + struct.pack("<I", zlib.crc32(staged)))
                result.flush()
                os.fsync(result.fileno())
            # Publish only a finished image. A hard link never overwrites a concurrent creator.
            os.link(image, output)
    return generation, files


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("source", "fresh", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    generation, files = migrate(args.source, args.fresh, args.output)
    print(f"Staged generation {generation} with {files} files. Boot the output disk alone to finish.")
