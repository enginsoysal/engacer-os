"""Verify atomic deletion of compact registry records through native V6."""

import ctypes as c
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "m11"))
from volume_host import Disk, ROOT, SOURCE, Volume, command, pinned_tools


def volume_library():
    tools = pinned_tools()
    work = ROOT / "build/m14-native/stage12/registry-flat-host"
    work.mkdir(parents=True, exist_ok=True)
    obj, dll = work / "volume.obj", work / "volume.dll"
    command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2",
             "-Wall", "-Wextra", "-Werror", "-ffreestanding", "-fno-builtin",
             "-fno-stack-protector", "-DENGINE_M7", "-DENGINE_M8", "-DENGINE_M11",
             "-DENGINE_M14", "-I", ROOT / "include", "-c",
             ROOT / "kernel/storage/volume6.c", "-o", obj])
    signatures = {
        "format": [], "mount": [], "mkdir": [c.c_char_p], "verify": [c.c_char_p],
        "put": [c.c_char_p, c.c_uint64, SOURCE, c.c_void_p],
        "remove_registry_key1412": [c.c_char_p],
    }
    command([tools["lld-link"], "/dll", "/noentry", "/nodefaultlib",
             *[f"/export:v6_{name}" for name in signatures], obj, f"/out:{dll}"])
    library = c.CDLL(str(dll))
    for name, args in signatures.items():
        getattr(library, f"v6_{name}").argtypes = [c.POINTER(Volume), *args]
    return library


def main():
    library = volume_library()
    key = b"/registry/k" + b"a" * 32
    records = [key, key + b"." + b"b" * 29, key + b"." + b"c" * 29]
    neighbor = b"/registry/k" + b"d" * 32

    @SOURCE
    def source(context, offset, out, count):
        c.memset(out, 65, count)
        return 0

    disk = Disk()
    volume = disk.volume()
    assert library.v6_format(c.byref(volume)) == 0
    assert library.v6_mkdir(c.byref(volume), b"/registry") == 0
    for path in [*records, neighbor]:
        assert library.v6_put(c.byref(volume), path, 1, source, None) == 0
    original = bytes(disk.data)
    disk.calls = 0
    assert library.v6_remove_registry_key1412(c.byref(volume), key) == 0
    operations = disk.calls
    assert all(library.v6_verify(c.byref(volume), path) == 3 for path in records)
    for point in range(1, operations + 1):
        trial = Disk(original)
        mounted = trial.volume()
        assert library.v6_mount(c.byref(mounted)) == 0
        trial.calls, trial.fail, trial.torn = 0, point, True
        assert library.v6_remove_registry_key1412(c.byref(mounted), key) != 0
        trial.fail = 0
        recovered = trial.volume()
        assert library.v6_mount(c.byref(recovered)) == 0
        status = [library.v6_verify(c.byref(recovered), path) for path in records]
        assert status in ([0, 0, 0], [3, 3, 3]), (point, status)
        assert library.v6_verify(c.byref(recovered), neighbor) == 0
    print(f"Atomic registry deletion passed at all {operations} storage interruption points.")


if __name__ == "__main__":
    main()
