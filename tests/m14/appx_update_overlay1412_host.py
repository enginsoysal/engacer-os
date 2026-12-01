"""Exercise the native MSIX overlay transaction, including interrupted writes."""
import ctypes as c
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tests/m11"), str(ROOT / "tools/build")]
from volume_host import Disk, SOURCE, Volume
from m1 import command, pinned_tools


def run(library):
    vp = c.POINTER(Volume)
    for name in ("format", "mount"):
        getattr(library, f"v6_{name}").argtypes = [vp]
    library.v6_mkdir.argtypes = [vp, c.c_char_p]
    library.v6_put.argtypes = [vp, c.c_char_p, c.c_uint64, SOURCE, c.c_void_p]
    library.v6_read.argtypes = [vp, c.c_char_p, c.c_uint64, c.c_void_p,
                                c.c_uint, c.POINTER(c.c_uint)]
    library.v6_overlay_files1412.argtypes = [vp, c.c_char_p, c.c_char_p,
                                            c.POINTER(c.c_uint8)]
    target, stage = b"/AppA", b"/AppA/Stage"
    base = Disk()
    volume = base.volume()
    assert library.v6_format(c.byref(volume)) == 0
    for directory in (target, stage, b"/AppB"):
        assert library.v6_mkdir(c.byref(volume), directory) == 0

    def put(path, data):
        @SOURCE
        def supply(_, offset, out, length):
            c.memmove(out, data[offset:offset + length], length)
            return 0
        assert library.v6_put(c.byref(volume), path, len(data), supply, None) == 0

    original = {b"/AppA/obsolete": b"old", b"/AppA/current": b"before", b"/AppB/other": b"keep"}
    updated = {b"/AppA/current": b"after", b"/AppA/new": b"new", b"/AppB/other": b"keep"}
    for path, data in original.items():
        put(path, data)
    put(stage + b"/current", b"after")
    put(stage + b"/new", b"new")

    def snapshot(v):
        result = {}
        for entry in v.entries:
            path = bytes(entry.path)
            if entry.kind != 1 or path.startswith(stage + b"/"):
                continue
            out, count = c.create_string_buffer(entry.size), c.c_uint()
            assert library.v6_read(c.byref(v), path, 0, out, entry.size, c.byref(count)) == 0
            assert count.value == entry.size
            result[path] = out.raw
        return result

    def apply(v, remove_path):
        index = next(i for i, entry in enumerate(v.entries) if bytes(entry.path) == remove_path)
        mask = (c.c_uint8 * 128)()
        mask[index // 8] = 1 << (index % 8)
        return library.v6_overlay_files1412(c.byref(v), stage, target, mask)

    def start():
        disk = Disk(base.data)
        v = disk.volume()
        assert library.v6_mount(c.byref(v)) == 0
        return disk, v

    invalid, v = start()
    assert apply(v, b"/AppB/other") != 0 and snapshot(v) == original
    intact, v = start()
    offset = intact.calls
    assert apply(v, b"/AppA/obsolete") == 0
    calls = intact.calls - offset
    assert snapshot(v) == updated

    for fault in range(1, calls + 1):
        for torn in (False, True):
            disk, v = start()
            disk.fail, disk.torn = disk.calls + fault, torn
            apply(v, b"/AppA/obsolete")
            disk.fail = 0
            restarted = disk.volume()
            assert library.v6_mount(c.byref(restarted)) == 0
            assert snapshot(restarted) in (original, updated), (fault, torn)
    print(f"Native MSIX overlay passed add/replace/remove, foreign-path refusal and {calls * 2} write/flush fault cases.")


if __name__ == "__main__":
    tools = pinned_tools()
    with TemporaryDirectory() as work:
        obj, dll = Path(work) / "volume.obj", Path(work) / "volume.dll"
        command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-std=c17", "-O2",
                 "-Wall", "-Wextra", "-Werror", "-ffreestanding", "-fno-builtin",
                 "-fno-stack-protector", "-mno-stack-arg-probe", "-DENGINE_M7", "-DENGINE_M8",
                 "-DENGINE_M11", "-DENGINE_M14", "-I", ROOT / "include", "-c",
                 ROOT / "kernel/storage/volume6.c", "-o", obj])
        exports = ("format", "mount", "mkdir", "put", "read", "overlay_files1412")
        command([tools["lld-link"], "/dll", "/noentry", "/nodefaultlib",
                 *["/export:v6_" + name for name in exports], obj, "/out:" + str(dll)])
        library = c.CDLL(str(dll))
        try:
            run(library)
        finally:
            c.windll.kernel32.FreeLibrary(c.c_void_p(library._handle))
