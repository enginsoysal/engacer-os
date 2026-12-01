"""Compare the PA19 reader with real Windows PatchAPI output on disposable data."""
import ctypes
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
import zlib

ROOT = Path(__file__).resolve().parents[2]


class Patch(ctypes.Structure):
    _fields_ = [(name, ctypes.c_uint32) for name in (
        "base_bytes", "target_bytes", "base_crc", "target_crc",
        "stream_offset", "stream_bytes", "large_window",
    )]


with TemporaryDirectory() as work:
    folder = Path(work)
    dll = folder / "pa19.dll"
    adapter = folder / "allocator.c"
    adapter.write_text(
        "#include <stddef.h>\nvoid *malloc(size_t);\nvoid free(void *);\nvoid *alloc8(size_t n) { return malloc(n); }\n"
        "void free8(void *p) { free(p); }\n", encoding="ascii",
    )
    subprocess.run(
        ["clang", "-std=c17", "-Wall", "-Wextra", "-Werror", "-shared",
         "-DMSPACK_NO_DEFAULT_SYSTEM", "-DSIZEOF_OFF_T=8", "-DDEBUG=0",
         "-I", str(ROOT / "third_party/libmspack-port"),
         "-I", str(ROOT / "third_party/libmspack"),
         str(ROOT / "user/windows8/pa19-patch1412.c"),
         str(ROOT / "third_party/libmspack/lzxd.c"), str(adapter),
         "-Wl,/export:pa19_read1412,/export:pa19_decode1412", "-o", str(dll)],
        check=True,
    )
    library = ctypes.CDLL(str(dll))
    read = library.pa19_read1412
    read.argtypes = [ctypes.c_char_p, ctypes.c_uint, ctypes.POINTER(Patch)]
    create = ctypes.WinDLL("mspatchc", use_last_error=True).CreatePatchFileW
    create.argtypes = [ctypes.c_wchar_p] * 3 + [ctypes.c_uint32, ctypes.c_void_p]
    apply = ctypes.WinDLL("mspatcha", use_last_error=True).ApplyPatchToFileW
    apply.argtypes = [ctypes.c_wchar_p] * 3 + [ctypes.c_uint32]

    old, new, delta, rebuilt = [folder / name for name in ("old.txt", "new.txt", "patch.pat", "rebuilt.txt")]
    original = b"Engacer OS patch compatibility fixture\r\n" * 4096
    updated = original[:2048] + b"replacement text" + original[2064:] + b"\r\n"
    old.write_bytes(original)
    new.write_bytes(updated)
    assert create(str(old), str(new), str(delta), 1, None), ctypes.get_last_error()
    assert apply(str(delta), str(old), str(rebuilt), 0), ctypes.get_last_error()
    assert rebuilt.read_bytes() == updated
    raw = delta.read_bytes()

    patch = Patch()
    assert read(raw, len(raw), ctypes.byref(patch)) == 0
    assert (patch.base_bytes, patch.target_bytes) == (len(original), len(updated))
    assert (patch.base_crc, patch.target_crc) == (zlib.crc32(original), zlib.crc32(updated))
    assert patch.stream_bytes > 0 and patch.stream_offset + patch.stream_bytes + 4 == len(raw)
    for count in range(len(raw)):
        assert read(raw, count, ctypes.byref(patch)) != 0
    damaged = raw[:-1] + bytes([raw[-1] ^ 1])
    assert read(damaged, len(damaged), ctypes.byref(patch)) == 13
    decode = library.pa19_decode1412
    decode.argtypes = [ctypes.c_char_p, ctypes.c_uint, ctypes.c_char_p,
                       ctypes.c_uint, ctypes.c_void_p, ctypes.c_uint]
    target = ctypes.create_string_buffer(len(updated))
    status = decode(raw, len(raw), original, len(original), target, len(updated))
    assert status == 0, status
    assert target.raw == updated
    assert decode(raw, len(raw), b"X" + original[1:], len(original), target, len(updated)) == 13
    print("PA19 metadata and reconstructed bytes agree with the Windows PatchAPI round trip.")
    del decode

    del read
    ctypes.windll.kernel32.FreeLibrary(ctypes.c_void_p(library._handle))
