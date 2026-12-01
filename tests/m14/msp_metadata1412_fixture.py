"""Construct compound MSP metadata fixtures without patch file payloads."""
import ctypes
import os
import struct
import subprocess
from tempfile import TemporaryDirectory
import zlib
from pathlib import Path

FREE, END, FAT = 0xffffffff, 0xfffffffe, 0xfffffffd
CABINET_CONTENTS = b"Engacer OS patch cabinet test data"
INTERRUPT_CONTENTS = CABINET_CONTENTS * (2 * 1024 * 1024 // len(CABINET_CONTENTS))
CLSID = bytes.fromhex("84100c0000000000c000000000000046")
PRODUCT = "{23170F69-40C1-2702-2606-000001000000}"

def summary(properties):
    values = {1: struct.pack("<II", 2, 1252)}
    for key, value in properties.items():
        if isinstance(value, int):
            values[key] = struct.pack("<II", 3, value)
        else:
            text = value.encode("ascii") + b"\0"
            values[key] = struct.pack("<II", 30, len(text)) + text + bytes(-len(text) % 4)
    offset = 8 + 8 * len(values)
    index = bytearray()
    for key, value in values.items():
        index.extend(struct.pack("<II", key, offset))
        offset += len(value)
    return (struct.pack("<HHI16sI16sI", 0xfffe, 0, 0, bytes(16), 1,
                        bytes.fromhex("e0859ff2f94f6810ab9108002b27b3d9"), 48)
            + struct.pack("<II", offset, len(values)) + index + b"".join(values.values()))

def entry(name, kind, start=END, size=0, left=FREE, right=FREE, child=FREE, class_id=0, color=1):
    result = bytearray(128)
    text = (name + "\0").encode("utf-16le")
    result[:len(text)] = text
    struct.pack_into("<HBBIII", result, 64, len(text), kind, color, left, right, child)
    if class_id:
        result[80:96] = bytes([class_id]) + CLSID[1:]
    struct.pack_into("<IQ", result, 116, start, size)
    return result

def cabinet(contents=CABINET_CONTENTS):
    member = b"History.txt\0"
    blocks = []
    for offset in range(0, len(contents), 32768):
        block = contents[offset:offset+32768]
        compressor = zlib.compressobj(wbits=-15)
        payload = b"CK" + compressor.compress(block) + compressor.flush()
        blocks.append(struct.pack("<IHH", 0, len(payload), len(block)) + payload)
    payload = b"".join(blocks)
    data_offset = 44 + 16 + len(member)
    total_bytes = data_offset + len(payload)
    header = struct.pack("<4sIIIII2B5H", b"MSCF", 0, total_bytes, 0, 44, 0, 3, 1, 1, 1, 0, 0, 0)
    folder = struct.pack("<IHH", data_offset, len(blocks), 1)
    file_record = struct.pack("<IIHHHH", len(contents), 0, 0, 0, 0, 0)
    return header + folder + file_record + member + payload


def windows_delta(msi):
    with TemporaryDirectory() as temporary:
        work = Path(temporary)
        cabinet_file = work / "product.cab"
        zip_tool = Path(os.environ["ProgramFiles"]) / "7-Zip/7z.exe"
        subprocess.run([str(zip_tool), "x", "-tCompound", "-y", f"-o{work}",
                        str(msi.resolve()), cabinet_file.name], check=True,
                       stdout=subprocess.DEVNULL)
        subprocess.run(["expand.exe", "-F:History.txt", str(cabinet_file), str(work)],
                       check=True, stdout=subprocess.DEVNULL)
        old = work / "History.txt"
        updated = old.read_bytes() + b"\r\nEngacer OS PA19 native fixture\r\n"
        new, delta = work / "updated.txt", work / "delta.pat"
        new.write_bytes(updated)
        create = ctypes.WinDLL("mspatchc", use_last_error=True).CreatePatchFileW
        create.argtypes = [ctypes.c_wchar_p] * 3 + [ctypes.c_uint32, ctypes.c_void_p]
        if not create(str(old), str(new), str(delta), 1, None):
            raise ctypes.WinError(ctypes.get_last_error())
        return updated, delta.read_bytes()


def make(path, product, contents=CABINET_CONTENTS, delta=None):
    root_summary = summary({7: product, 8: ":T;:#T", 9: "{12345678-0000-0000-0000-123456789012}"})
    transform = summary({7: "x64;1033",
        9: f"{PRODUCT}26.6.0;{PRODUCT}26.7.0;{{12345678-0000-0000-0000-123456789012}}",
        16: 0x1220000})
    mini_stream, mini_fat, starts = bytearray(), [], []
    strings = (b"ProductVersion", b"26.7.0", b"History.txt", b"#PatchCab")
    string_pool = struct.pack("<I", 1252) + b"".join(struct.pack("<HH", len(text), 1) for text in strings)
    string_data = b"".join(strings)
    property_row = struct.pack("<3H", 2, 1, 2)
    file_row = struct.pack("<HHI", 8, 3, 0x80000000 + len(contents))
    media_row = struct.pack("<HHIH", 10, 0x8001, 0x80000000 + 107, 4)
    patch_cabinet = cabinet(delta if delta is not None else contents)
    patch_id = b"{12345678-0000-0000-0000-123456789012}"
    companion_strings = (b"PatchPackage", b"PatchId", b"Media_", patch_id)
    if delta is not None:
        companion_strings += (b"Patch", b"File_", b"Sequence", b"PatchSize", b"History.txt")
    companion_pool = struct.pack("<I", 1252) + b"".join(
        struct.pack("<HH", len(text), 1) for text in companion_strings
    )
    companion_data = b"".join(companion_strings)
    added_table = struct.pack("<2H", 0x101, 1)
    added_columns = struct.pack("<10H", 0x401, 1, 0, 2, 0xa924, 0x401, 1, 0x8002, 3, 0x8102)
    added_patch = struct.pack("<3H", 0x201, 4, 0x8001)
    delta_stream = ()
    if delta is not None:
        added_table += struct.pack("<2H", 0x101, 5)
        added_columns += b"".join(struct.pack("<5H", 0x401, 5, 0, name, kind)
                                   for name, kind in ((6, 0xa948), (7, 0xa102), (8, 0x8104)))
        delta_stream = (struct.pack("<HHHI", 0x301, 9, 0x8000 + 107, 0x80000000 + len(delta)),)
    for content in (root_summary, transform, transform, property_row, string_data, string_pool,
                    file_row, media_row, added_table, added_columns, added_patch,
                    companion_data, companion_pool, *delta_stream):
        start = len(mini_fat)
        count = (len(content)+63)//64
        starts.append(start)
        mini_stream.extend(content + bytes(-len(content)%64))
        mini_fat.extend(range(start+1, start+count))
        mini_fat.append(END)
    mini_sectors = (len(mini_stream)+511)//512
    cabinet_sector = 7 + mini_sectors
    if len(patch_cabinet) < 4096:
        cabinet_sector = len(mini_fat)
        count = (len(patch_cabinet)+63)//64
        mini_stream.extend(patch_cabinet + bytes(-len(patch_cabinet)%64))
        mini_fat.extend(range(cabinet_sector+1, cabinet_sector+count))
        mini_fat.append(END)
        cabinet_sectors = 0
    else:
        cabinet_sectors = (len(patch_cabinet)+511)//512
    header = bytearray(512)
    header[:8] = bytes.fromhex("d0cf11e0a1b11ae1")
    struct.pack_into("<HHHHH", header, 24, 0x3e, 3, 0xfffe, 9, 6)
    struct.pack_into("<9I", header, 40, 0, 1, 0, 0, 4096, 5, 1, END, 0)
    struct.pack_into("<109I", header, 76, 6, *([FREE]*108))
    entries = [
        entry("Root Entry",5,7,len(mini_stream),child=2,class_id=0x86),
        entry("T",1,child=7,class_id=0x82),
        entry("#T",1,left=1,right=16,child=14,class_id=0x82),
        entry("\x05SummaryInformation",2,starts[0],len(root_summary),color=0),
        entry("\x05SummaryInformation",2,starts[1],len(transform),color=0),
        entry("\x05SummaryInformation",2,starts[2],len(transform),color=0),
        entry("\u4840Property", 2, starts[3], len(property_row), color=0),
        entry("\u4840_StringData", 2, starts[4], len(string_data), left=10, right=8),
        entry("\u4840_StringPool", 2, starts[5], len(string_pool), right=4),
        entry("\u4840File", 2, starts[6], len(file_row), color=0),
        entry("\u4840Media", 2, starts[7], len(media_row), left=9, right=6),
        entry("\u4840_Tables", 2, starts[8], len(added_table), left=17 if delta_stream else FREE, color=0),
        entry("\u4840_Columns", 2, starts[9], len(added_columns), left=11, right=13),
        entry("\u4840PatchPackage", 2, starts[10], len(added_patch), color=0),
        entry("\u4840_StringData", 2, starts[11], len(companion_data), left=12, right=15),
        entry("\u4840_StringPool", 2, starts[12], len(companion_pool), right=5),
        entry("PatchCab", 2, cabinet_sector, len(patch_cabinet), right=3),
    ]
    if delta_stream:
        entries.append(entry("\u4840Patch", 2, starts[13], len(delta_stream[0]), color=0))
    directory = b"".join(entries).ljust(2560,b"\0")
    mini_index=struct.pack("<128I",*mini_fat,*([FREE]*(128-len(mini_fat))))
    sectors = (len(mini_stream)+511)//512
    chains = [1,2,3,4,END,END,FAT,*range(8,7+sectors),END]
    if cabinet_sectors:
        chains.extend(range(cabinet_sector+1,cabinet_sector+cabinet_sectors))
        chains.append(END)
    allocation=struct.pack("<128I",*chains,*([FREE]*(128-len(chains))))
    data = header+directory+mini_index+allocation+mini_stream+bytes(-len(mini_stream)%512)
    if cabinet_sectors:
        data += patch_cabinet + bytes(-len(patch_cabinet)%512)
    path.write_bytes(data)
