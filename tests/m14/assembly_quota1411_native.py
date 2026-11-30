"""Verify the assembly cache ceilings through guest Windows file APIs."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import replay7

replay7.REPLACEMENTS.append(("EngacerOS-M14STAGE2", "EngacerOS-M14STAGE11"))
sys.meta_path.insert(0, replay7.ReplayLoader())
from inspect_native2 import ROOT, StoppedDisk, c, clone, f, library, output, t, ui


def main():
    stage = ROOT / "build/m14-native/stage11"
    out = stage / "assembly-quota"
    out.mkdir(exist_ok=True)
    metadata = json.loads(ui.manifest_path12().read_bytes())
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    assert baseline["passed"] and baseline["build_id"] == metadata["build_id"]
    original = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
                / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, original, "m1411-assembly-quota")
    source = out / "probe.c"
    source.write_text(r"""
__declspec(dllimport) int CreateDirectoryW(const wchar_t *, void *);
__declspec(dllimport) int RemoveDirectoryW(const wchar_t *);
__declspec(dllimport) int MoveFileW(const wchar_t *, const wchar_t *);
__declspec(dllimport) int DeleteFileW(const wchar_t *);
__declspec(dllimport) void ExitProcess(unsigned);
static const wchar_t *volatile over = L"C:\\Users\\Owner\\AppData\\Local\\assembly\\over";
void entry(void) {
    if (CreateDirectoryW(over, 0))
        ExitProcess(10);
    if (!RemoveDirectoryW(L"C:\\Users\\Owner\\AppData\\Local\\assembly\\seed0"))
        ExitProcess(11);
    if (!CreateDirectoryW(L"C:\\Users\\Owner\\AppData\\Local\\assembly\\replacement", 0))
        ExitProcess(12);
    const wchar_t *source = L"C:\\Users\\Owner\\Downloads\\quota-source.bin";
    const wchar_t *target = L"C:\\Users\\Owner\\AppData\\Local\\assembly\\quota.bin";
    if (!RemoveDirectoryW(L"C:\\Users\\Owner\\AppData\\Local\\assembly\\replacement"))
        ExitProcess(13);
    if (MoveFileW(source, target))
        ExitProcess(14);
    if (!DeleteFileW(L"C:\\Users\\Owner\\AppData\\Local\\assembly\\page.bin"))
        ExitProcess(15);
    if (!MoveFileW(source, target))
        ExitProcess(16);
    ExitProcess(37);
}
""", encoding="ascii")
    definition = out / "kernel32.def"
    definition.write_text("LIBRARY kernel32.dll\nEXPORTS\nCreateDirectoryW\nRemoveDirectoryW\nMoveFileW\nDeleteFileW\nExitProcess\n",
                          encoding="ascii")
    lib, obj, exe = (out / name for name in ("kernel32.lib", "probe.obj", "probe.exe"))
    subprocess.run(["lld-link", "/lib", "/machine:x64", f"/def:{definition}", f"/out:{lib}"], check=True)
    subprocess.run(["clang", "--target=x86_64-pc-windows-msvc", "-include", "stddef.h",
                    "-ffreestanding", "-c", str(source), "-o", str(obj)], check=True)
    subprocess.run(["lld-link", "/nodefaultlib", "/subsystem:console", "/entry:entry",
                    f"/out:{exe}", str(obj), str(lib)], check=True)

    def boot(name):
        guest = ui.guest(work / name, disk, media="installed", ready="M7_DESKTOP_READY",
                         resolution=(1920, 1080), ram=512)
        ui.s.normal_boot(guest)
        return guest

    def front(guest):
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.launch(guest, pointer, "windows apps", 19)
        return pointer

    with boot("install") as guest:
        pointer = front(guest)
        pointer.desktop(12001, True)
        start = len(guest.log())
        pointer.desktop(12003, True, settle=False)
        guest.wait("M8_JOB_DONE", start, 240)

    root = "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"
    cache = root + "/.Engacer/Assembly"
    profile = cache + "/" + hashlib.sha256(b"/Users/Owner").hexdigest()[:32]
    volume = StoppedDisk(disk, library())
    try:
        for directory in (root + "/.Engacer", cache, profile):
            volume.mkdir(directory)
        for index in range(124):
            volume.mkdir(f"{profile}/seed{index}")
        volume.put(profile + "/filler.bin", bytes(64 * 1024 * 1024 - 4096))
        volume.put(profile + "/page.bin", bytes(4096))
        volume.put("/Users/Owner/Downloads/quota-source.bin", b"Q")
        volume.put(root + "/7z.exe", exe.read_bytes())
    finally:
        volume.close()
    with boot("probe") as guest:
        pointer = front(guest)
        start = len(guest.log())
        pointer.desktop(12005, True, settle=False)
        guest.wait("M142_ROOT_EXIT", start, 240)
        pointer.drain()
        state, message, console = output(guest)
        assert state[2] == 37, (state, message, console)
        entries = f.entries(guest)
        assert profile + "/over" not in entries and profile + "/seed0" not in entries
        assert profile + "/replacement" not in entries and profile + "/page.bin" not in entries
        assert entries[profile + "/quota.bin"]["size"] == 1
        assert "/Users/Owner/Downloads/quota-source.bin" not in entries
        assert sum(path == cache or path.startswith(cache + "/") for path in entries) == 127
    report = dict(passed=True, build_id=metadata["build_id"], iso_sha256=baseline["iso_sha256"],
                  max_entries=128, max_allocated_bytes=64 * 1024 * 1024,
                  overflow_denied=True, replacement_after_delete=True,
                  incoming_move_denied_at_byte_limit=True, move_after_delete=True)
    (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
