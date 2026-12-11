"""Check the real kernel pointer capture broker with independent owners."""
import ctypes
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from m1 import command, pinned_tools


def main():
    out = ROOT / "build/m14-native/stage13/capture-host"
    out.mkdir(parents=True, exist_ok=True)
    obj = out / "capture.obj"
    dll = out / "capture.dll"
    tools = pinned_tools()
    command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2", "-Wall", "-Wextra",
             "-Werror", "-ffreestanding", "-fno-builtin", "-fno-stack-protector",
             "-I", ROOT / "include", "-c", ROOT / "tests/m14/capture1413_host.c", "-o", obj])
    command([tools["lld-link"], "/dll", "/noentry", "/nodefaultlib", "/timestamp:0",
             "/out:" + str(dll), obj])
    capture = ctypes.CDLL(str(dll)).capture1413
    capture.restype = ctypes.c_uint
    result = capture()
    if result != 0:
        raise RuntimeError(f"Kernel capture check failed at case {result}")
    print("PASS 11 kernel pointer capture assertions")


if __name__ == "__main__":
    main()
