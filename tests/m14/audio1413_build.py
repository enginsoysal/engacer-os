"""Build the native x64 import probe for M14.13 HDA acceptance."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from m1 import command, pinned_tools


def build(out, check_status=False, without_controller=False, standalone=False, expect_busy=False):
    out.mkdir(parents=True, exist_ok=True)
    tools = pinned_tools()
    paths = []
    exports = {
        "winmm": ("PlaySoundW",),
        "kernel32": ("Sleep", "ExitProcess", "GetStdHandle", "WriteFile", "GetCommandLineW",
                     "CreateProcessW", "WaitForSingleObject", "GetExitCodeProcess", "CloseHandle", "GetLastError"),
    }
    if standalone:
        exports["kernel32"] += ("GetModuleFileNameW",)
    for dll, names in exports.items():
        definition = out / (dll + ".def")
        library = out / (dll + ".lib")
        definition.write_bytes(("LIBRARY " + dll + ".dll\nEXPORTS\n" + "\n".join(names) + "\n").encode())
        command([tools["lld-link"], "/lib", "/machine:x64", "/def:" + str(definition),
                 "/out:" + str(library)])
        paths.append(library)
    obj = out / "audio1413.obj"
    exe = out / "audio1413.exe"
    defines = ["-DCHECK_AUDIO_STATUS1413"] if check_status else []
    if without_controller:
        defines.append("-DAUDIO_NO_CONTROLLER1413")
    if standalone:
        defines.append("-DAUDIO_STANDALONE1413")
    if expect_busy:
        defines.append("-DAUDIO_EXPECT_BUSY1413")
    command([tools["clang"], *defines, "--target=x86_64-pc-windows-msvc", "-O2", "-Wall", "-Wextra",
             "-Werror", "-ffreestanding", "-fno-builtin", "-fno-stack-protector", "-c",
             ROOT / "tests/m14/audio1413_probe.c", "-o", obj])
    command([tools["lld-link"], "/nodefaultlib", "/timestamp:0", "/subsystem:console",
             "/entry:entry", "/dynamicbase", "/fixed:no", "/out:" + str(exe), obj, *paths])
    return exe


if __name__ == "__main__":
    build(ROOT / "build/m14-native/stage13/audio/fixture")
