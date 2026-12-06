"""Verify CLR detection and classified refusal in an installed M14.11 guest."""
import ctypes
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import time
import replay7

REVISION = "stage12final" if "--stage12final" in sys.argv else "stage11"
ARTIFACT = "EngacerOS-M14" + REVISION.upper()
replay7.REPLACEMENTS.append(("EngacerOS-M14STAGE2", ARTIFACT))
if REVISION == "stage12final":
    replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7", ARTIFACT),
                                 ("m14stage7", "m14" + REVISION)))
sys.meta_path.insert(0, replay7.ReplayLoader())
from inspect_native2 import ROOT, StoppedDisk, c, check, clone, f, library, output, t, ui


def optional_probe(out, compiler, source):
    dll = out / "Managed.dll"
    subprocess.run([str(compiler), "/nologo", "/platform:x64", "/target:library",
                    f"/out:{dll}", str(source)], check=True)
    definition = out / "kernel32.def"
    obj = out / "optional.obj"
    lib = out / "kernel32.lib"
    exe = out / "optional.exe"
    definition.write_text("LIBRARY kernel32.dll\nEXPORTS\nLoadLibraryA\nGetLastError\n"
                          "ExitProcess\nGetStdHandle\nWriteFile\nGetProcAddress\nCreateFileW\nReadFile\nCloseHandle\nVirtualProtect\nSetLastError\nSetEnvironmentVariableW\n"
                          "AddVectoredExceptionHandler\nRemoveVectoredExceptionHandler\nGetModuleHandleW\nGetModuleFileNameW\nGetCurrentProcess\nReadProcessMemory\n",
                          encoding="ascii")
    subprocess.run(["lld-link", "/lib", "/machine:x64", f"/def:{definition}",
                    f"/out:{lib}"], check=True)
    registry_def = out / "framework-advapi.def"
    registry_lib = out / "framework-advapi.lib"
    registry_def.write_text(
        "LIBRARY advapi32.dll\nEXPORTS\nRegOpenKeyExW\nRegQueryValueExW\nRegCloseKey\n",
        encoding="ascii")
    subprocess.run(["lld-link", "/lib", "/machine:x64", f"/def:{registry_def}",
                    f"/out:{registry_lib}"], check=True)
    launchers = []
    override = ["-DTRACE_FRAMEWORK_ENVIRONMENT"] if "--framework-env" in sys.argv else []
    if "--framework-system-shim" in sys.argv:
        override.append("-DTRACE_SYSTEM_SHIM")
    runtime = ["-DTRACE_RUNTIME_START"] if "--framework-start" in sys.argv else []
    if "--framework-managed-method" in sys.argv:
        if not runtime:
            raise ValueError("--framework-managed-method requires --framework-start")
        runtime.append("-DTRACE_MANAGED_METHOD")
    hosting = ["-DTRACE_FRAMEWORK", "-DTRACE_HOSTING", *runtime]
    for flags in ([], ["-DTRACE_FRAMEWORK"], hosting,
                  [*hosting, "-DTRACE_PRIVATE_REGISTRY", *override]):
        subprocess.run(["clang", "--target=x86_64-pc-windows-msvc", "-O2", "-Wall", "-Wextra",
                        "-Werror", "-ffreestanding", "-fno-builtin", "-fno-stack-protector",
                        *flags, "-c", str(ROOT / "tests/m14/clr_probe1411.c"), "-o", str(obj)],
                       check=True)
        subprocess.run(["lld-link", "/nodefaultlib", "/timestamp:0", "/subsystem:console",
                        "/entry:entry", "/dynamicbase", "/fixed:no",
                        f"/out:{exe}", str(obj), str(lib), str(registry_lib)], check=True)
        launchers.append(exe.read_bytes())
    return dll.read_bytes(), *launchers


def notification_probe(out, gpu_color=None, audio_owner=False):
    out.mkdir(parents=True, exist_ok=True)
    source = ROOT / "tests/m14/dll_notifications1411.c"
    definition = out / "notify-kernel32.def"
    lib = out / "notify-kernel32.lib"
    imports = ("LoadLibraryA GetProcAddress DisableThreadLibraryCalls CreateThread "
               "WaitForSingleObject CloseHandle ExitProcess GetStdHandle WriteFile "
               "GetCurrentProcess GetCurrentProcessId GetLastError OpenProcess ReadProcessMemory "
               "QueryActCtxW CreateActCtxW ActivateActCtx DeactivateActCtx ReleaseActCtx GetModuleHandleW "
               "GetModuleFileNameA GetModuleHandleExW RtlPcToFileHeader FreeLibrary "
               "GetModuleFileNameW CreateFileW ReadFile "
               "GetCurrentThread SetThreadGroupAffinity SetThreadIdealProcessor "
               "GetCurrentProcessorNumber GetLogicalProcessorInformation "
               "GetWriteWatch ResetWriteWatch VirtualLock VirtualUnlock "
               "GetConsoleTitleW SetConsoleTitleW FreeConsole AllocConsole "
               "IsProcessInJob QueryInformationJobObject "
               "WaitNamedPipeW PeekNamedPipe CreatePipe CreateNamedPipeW ConnectNamedPipe DisconnectNamedPipe "
               "CreateThreadpoolTimer SetThreadpoolTimer CloseThreadpoolTimer CreateEventW SetEvent "
               "CreateMemoryResourceNotification QueryMemoryResourceNotification "
               "InitializeSListHead InterlockedPushEntrySList InterlockedPopEntrySList InterlockedFlushSList "
               "SwitchToThread GetTickCount ResumeThread QueueUserAPC SleepEx "
               "EnumTimeFormatsW EnumCalendarInfoExW GetCalendarInfoW "
               "GetDiskFreeSpaceA GetDiskFreeSpaceW "
               "CreateFileMappingW MapViewOfFile MapViewOfFileEx FlushViewOfFile UnmapViewOfFile "
               "SearchPathW GetNLSVersionEx GetSystemDefaultLCID SetNamedPipeHandleState TransactNamedPipe "
               "CreateIoCompletionPort PostQueuedCompletionStatus GetQueuedCompletionStatus "
               "GetThreadLocale SetThreadLocale GetLocaleInfoW ResolveLocaleName GetUserDefaultLocaleName GetUserPreferredUILanguages FlushProcessWriteBuffers ProcessIdToSessionId "
               "GetOverlappedResult DeleteFileW SetThreadContext GetThreadContext GetEnabledXStateFeatures InitializeContext "
               "SetXStateFeaturesMask GetXStateFeaturesMask CopyContext GetThreadPriority SetThreadPriority SignalObjectAndWait "
               "IsThreadAFiber GetThreadTimes QueryThreadCycleTime Beep RtlCaptureContext RtlRestoreContext "
               "FindFirstFileExA FindNextFileA FindClose "
               "GetProcessHeap HeapCreate HeapDestroy HeapAlloc HeapFree HeapValidate "
               "GetSystemDefaultLCID GetUserDefaultLCID GetSystemDefaultLangID GetUserDefaultLangID "
               "GetWindowsDirectoryW GetSystemDirectoryW GetWindowsDirectoryA GetSystemDirectoryA "
               "SetLastError HeapSetInformation "
               "GetConsoleCP GetConsoleOutputCP GetConsoleMode WriteConsoleW ReadConsoleW "
               "SetThreadStackGuarantee AddVectoredExceptionHandler EncodePointer DecodePointer "
               "CreateMutexW OpenMutexW ReleaseMutex "
               "VirtualQuery VirtualAlloc VirtualProtect VirtualFree GetFullPathNameW FlushInstructionCache "
               "TlsAlloc TlsFree TlsGetValue TlsSetValue")
    definition.write_text("LIBRARY kernel32.dll\nEXPORTS\n" + "\n".join(imports.split()) + "\n",
                          encoding="ascii")
    subprocess.run(["lld-link", "/lib", "/machine:x64", f"/def:{definition}", f"/out:{lib}"],
                   check=True)
    shell_definition = out / "notify-shlwapi.def"
    shell_lib = out / "notify-shlwapi.lib"
    shell_definition.write_text("LIBRARY shlwapi.dll\nEXPORTS\nUrlIsW\n", encoding="ascii")
    subprocess.run(["lld-link", "/lib", "/machine:x64", f"/def:{shell_definition}",
                    f"/out:{shell_lib}"], check=True)
    trace_definition = out / "notify-advapi32.def"
    trace_lib = out / "notify-advapi32.lib"
    trace_definition.write_text("LIBRARY advapi32.dll\nEXPORTS\n"
                                "EventRegister\nEventUnregister\nEventWrite\nEventWriteTransfer\n"
                                "CryptGetDefaultProviderW\nCryptAcquireContextW\nCryptImportKey\n"
                                "CryptEncrypt\nCryptDecrypt\nCryptDestroyKey\nCryptReleaseContext\n"
                                "CryptCreateHash\nCryptHashData\nCryptDeriveKey\nCryptDestroyHash\n"
                                "CryptSetKeyParam\nCryptGetKeyParam\n",
                                encoding="ascii")
    subprocess.run(["lld-link", "/lib", "/machine:x64", f"/def:{trace_definition}",
                    f"/out:{trace_lib}"], check=True)
    version_source = out / "notify-version.rc"
    version_resource = out / "notify-version.res"
    version_source.write_text(
        "1 VERSIONINFO\nFILEVERSION 1,2,3,4\nPRODUCTVERSION 1,2,3,4\nBEGIN\nEND\n",
        encoding="ascii")
    subprocess.run(["llvm-rc", f"/fo{version_resource}", str(version_source)], check=True)
    dll = out / "notify.dll"
    exe = out / "notify.exe"
    obj = out / "notify.obj"
    gpu_flags, gpu_libs = [], []
    if gpu_color is not None:
        gpu_definition, gpu_lib = out / "gpu.def", out / "gpu.lib"
        gpu_definition.write_text("LIBRARY engacergpu.dll\nEXPORTS\n"
                                  "EngacerGpuCreateContext\nEngacerGpuClear\n"
                                  "EngacerGpuReadPixels\nEngacerGpuDeleteContext\n", encoding="ascii")
        subprocess.run(["lld-link", "/lib", "/machine:x64", f"/def:{gpu_definition}", f"/out:{gpu_lib}"],
                       check=True)
        gpu_flags = [f"-DGPU_SERVICE_COLOR1413={gpu_color:#x}u"]
        gpu_libs = [str(gpu_lib)]
    if audio_owner:
        audio_definition, audio_lib = out / "audio.def", out / "audio.lib"
        audio_definition.write_text("LIBRARY winmm.dll\nEXPORTS\nPlaySoundW\n", encoding="ascii")
        subprocess.run(["lld-link", "/lib", "/machine:x64", f"/def:{audio_definition}",
                        f"/out:{audio_lib}"], check=True)
        gpu_flags.append("-DAUDIO_SERVICE_OWNER1413")
        gpu_libs.append(str(audio_lib))
    for image, flags, options in (
        (dll, ["-DNOTIFICATION_DLL"], ["/dll", "/entry:dll_entry", str(version_resource)]),
        (exe, gpu_flags, ["/subsystem:console", "/entry:entry", "/manifest:no", str(lib),
                          str(shell_lib), str(trace_lib), *gpu_libs]),
    ):
        subprocess.run(["clang", "--target=x86_64-pc-windows-msvc", "-O2", "-Wall", "-Wextra",
                        "-Werror", "-ffreestanding", "-fno-builtin", "-fno-stack-protector", "-mno-stack-arg-probe",
                        *flags, "-c", str(source), "-o", str(obj)], check=True)
        subprocess.run(["lld-link", "/nodefaultlib", "/timestamp:0", "/dynamicbase", "/fixed:no",
                        f"/out:{image}", str(obj), *options], check=True)
    return dll.read_bytes(), exe.read_bytes()


def typelib_probe(out):
    path = out / "ComFixture.tlb"
    pointer = ctypes.c_void_p
    automation = ctypes.WinDLL("oleaut32")
    automation.CreateTypeLib2.argtypes = [ctypes.c_int, ctypes.c_wchar_p,
                                          ctypes.POINTER(pointer)]
    library_object, record = pointer(), pointer()

    def call(obj, index, result, types=(), args=()):
        table = ctypes.cast(obj, ctypes.POINTER(ctypes.POINTER(pointer))).contents
        return ctypes.WINFUNCTYPE(result, pointer, *types)(table[index])(obj, *args)

    assert automation.CreateTypeLib2(3, str(path), ctypes.byref(library_object)) == 0
    try:
        integer, text = ctypes.c_int, ctypes.c_wchar_p
        assert call(library_object, 4, integer, (text,), ("EngacerFixture",)) == 0
        word = ctypes.c_uint16
        assert call(library_object, 5, integer, (word, word), (10, 11)) == 0
        assert call(library_object, 6, integer, (pointer,), (bytes([0x12]) + bytes(15),)) == 0
        assert call(library_object, 3, integer, (text, integer, ctypes.POINTER(pointer)),
                    ("FixtureRecord", 1, ctypes.byref(record))) == 0
        assert call(library_object, 12, integer) == 0
    finally:
        if record:
            call(record, 2, ctypes.c_uint)
        call(library_object, 2, ctypes.c_uint)
    return path.read_bytes()


def provision_registry(volume, product, include_policy):
    principal = b"/Machine/64"
    framework = rb"Software\Microsoft\.NETFramework"

    def digest(value):
        return hashlib.sha256(value).hexdigest()[:32]

    def put_value(key, name, text):
        canonical_key, canonical_name = key.lower(), name.lower()
        folder = product
        for segment in (".Engacer", "Registry", digest(principal), "k" + digest(canonical_key)):
            folder += "/" + segment
            volume.mkdir(folder)
        volume.put(folder + "/$key", struct.pack("<QQ256s768s768s",
                   0x314B52454734314D, 0, principal, canonical_key, key))
        data = (text + "\0").encode("utf-16le")
        volume.put(folder + "/v" + digest(canonical_name),
                   struct.pack("<QII256s768s256s256s", 0x315652454734314D,
                               1, len(data), principal, canonical_key, canonical_name, name) + data)

    put_value(framework, b"InstallRoot", "C:\\Windows\\Microsoft.NET\\Framework64\\")
    if include_policy:
        put_value(framework + rb"\policy\v4.0", b"30319", "30319-30319")


def provision_modern_runtime(volume, root, payload, version, crt):
    framework = payload / "shared/Microsoft.NETCore.App" / version
    for directory in ("System", "System/System32", "shared",
                      framework.parent.relative_to(payload).as_posix(),
                      framework.relative_to(payload).as_posix()):
        volume.mkdir(root + "/" + directory)
    for runtime in crt:
        volume.put(root + "/System/System32/" + runtime.name, runtime.read_bytes())
    for item in sorted(payload.iterdir()):
        if item.suffix in (".dll", ".json"):
            volume.put(root + "/" + item.name, item.read_bytes())
    for item in sorted(framework.iterdir()):
        if item.is_file() and len(item.name) <= 63:
            volume.put(root + "/" + item.relative_to(payload).as_posix(), item.read_bytes())
    for filename in ("DotnetProbe.exe", "helper32.exe"):
        volume.put(root + "/" + filename, (payload / filename).read_bytes())


def main():
    stage = ROOT / "build/m14-native" / REVISION
    out = stage / "clr-fixture"
    out.mkdir(parents=True, exist_ok=True)
    fixture = out / "Managed.exe"
    source = fixture.with_suffix(".cs")
    managed_method = "--framework-managed-method" in sys.argv
    managed_source = "public static class Program { public static int Main() { return 37; }"
    if managed_method:
        managed_source += " public static int Compute(string value) { return 100 + value.Length; }"
    source.write_text(managed_source + " }\n", encoding="ascii")
    compiler = Path(os.environ["WINDIR"]) / "Microsoft.NET/Framework64/v4.0.30319/csc.exe"
    subprocess.run([str(compiler), "/nologo", "/platform:x64", f"/out:{fixture}", str(source)],
                   check=True)
    assert subprocess.run([str(fixture)]).returncode == 37

    meta = json.loads(ui.manifest_path12().read_text(encoding="utf-8"))
    baseline = json.loads((stage / "compact/results.json").read_text(encoding="utf-8"))
    assert baseline["passed"] and baseline["build_id"] == meta["build_id"]
    original = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{REVISION}-compact"
                / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, original, "m1411-managed")
    product = "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"

    framework_cpu = "max,x2apic=off,rdrand=on" if "--framework-rdrand" in sys.argv else None

    def boot(name):
        framework_run = name == "framework-registry" or name.startswith("framework-pair-")
        extra = ["-cpu", framework_cpu] if framework_cpu and framework_run else []
        vm = ui.guest(work / name, disk, media="installed", ready="M7_DESKTOP_READY",
                      resolution=(1920, 1080), ram=512, extra=extra)
        ui.s.normal_boot(vm)
        return vm

    def desktop(guest):
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "windows apps", 19)
        return pointer

    with boot("install-control") as guest:
        pointer = desktop(guest)
        start = len(guest.log())
        pointer.desktop(12001, True)
        pointer.desktop(12003, True, settle=False)
        guest.wait("M8_JOB_", start, 420)
        assert "M8_JOB_DONE" in guest.log()[start:], guest.log()[start:][-1500:]

    data = fixture.read_bytes()
    invalid = bytearray(data)
    pe = struct.unpack_from("<I", data, 60)[0]
    struct.pack_into("<I", invalid, pe + 24 + 228, 1)
    volume = StoppedDisk(disk, library())
    try:
        volume.put("/Users/Owner/Downloads/Managed.exe", data)
        volume.put("/Users/Owner/Downloads/Invalid-clr.exe", bytes(invalid))
        volume.put(product + "/7z.exe", data)
    finally:
        volume.close()

    with boot("check-managed") as guest:
        pointer = desktop(guest)
        state, message, inspection = check(guest, pointer, "/Users/Owner/Downloads/Managed.exe")
        assert state[0] == 2 and state[2] == 0, (state, message, inspection)
        assert "CLR header present" in inspection and "No app code was executed." in inspection
        start = len(guest.log())
        pointer.desktop(12005, True, settle=False)
        guest.wait("M8_JOB_FAILED", start, 180)
        pointer.drain()
        state, message, execution = output(guest)
        assert state[0] == 3 and state[2] == 1, (state, message, execution)
        assert "requires CLR activation" in message + execution, (message, execution)
        invalid_state, invalid_message, invalid_text = check(
            guest, pointer, "/Users/Owner/Downloads/Invalid-clr.exe")
        assert invalid_state[0] == 3 and invalid_state[2] == 1, (invalid_state, invalid_text)
        assert "CLR directory is invalid" in invalid_message + invalid_text
        (out / "serial.log").write_text(guest.log(), encoding="utf-8")

    dll, launcher, framework_probe, hosting_probe, registry_probe = optional_probe(out, compiler, source)
    runtime_files = {}
    runtime_system_files = {}
    gac_identity = Path("assembly/GAC_64/mscorlib/v4.0_4.0.0.0__b77a5c561934e089/mscorlib.dll")
    gac_core = None
    machine_config = None
    windows_hosting_output = None
    if "--framework-start" in sys.argv:
        native_reference = out / "framework-start-reference.exe"
        native_reference.write_bytes(hosting_probe)
        reference = subprocess.run([str(native_reference)], cwd=out, capture_output=True,
                                   text=True, check=True, timeout=30)
        windows_hosting_output = reference.stdout
        assert "M1411_RUNTIME_START_HRESULT=00000000" in windows_hosting_output
        if managed_method:
            assert "M1411_MANAGED_METHOD_PASS" in windows_hosting_output
        runtime_files = {name: (compiler.parent / name).read_bytes()
                         for name in ("clr.dll", "clrjit.dll", "mscorlib.dll", "mscordacwks.dll")}
        assert hashlib.sha256(runtime_files["clr.dll"]).hexdigest() == (
            "121b975d4242a069be2f46e59b661b95c7c468e30c0a9820da1066d8e40df524"), (
                "The CLR IAT trace requires the recorded runtime image")
        windows = Path(os.environ["WINDIR"])
        gac_core = (windows / "Microsoft.NET" / gac_identity).read_bytes()
        machine_config = (compiler.parent / "Config/machine.config.default").read_bytes()
        system32 = windows / "System32"
        runtime_system_files = {
            name: (system32 / name).read_bytes()
            for name in ("vcruntime140_1_clr0400.dll", "vcruntime140_clr0400.dll",
                         "ucrtbase_clr0400.dll")
        }
    volume = StoppedDisk(disk, library())
    try:
        volume.put(product + "/Managed.dll", dll)
        volume.put(product + "/7z.exe", launcher)
    finally:
        volume.close()

    with boot("optional-managed") as guest:
        pointer = desktop(guest)
        start = len(guest.log())
        pointer.desktop(12005, True, settle=False)
        guest.wait("M8_JOB_DONE", start, 180)
        pointer.drain()
        optional_state, optional_message, optional_output = output(guest)
        assert optional_state[0] == 2 and optional_state[2] == 0, (
            optional_state, optional_message, optional_output)
        assert "M1411_OPTIONAL_CLR_PROBE_CONTINUED" in optional_output, optional_output
        (out / "optional-serial.log").write_text(guest.log(), encoding="utf-8")

    framework_shim = (Path(os.environ["WINDIR"]) / "System32/mscoree.dll").read_bytes()
    volume = StoppedDisk(disk, library())
    try:
        volume.put(product + "/mscoree.dll", framework_shim)
        volume.put(product + "/7z.exe", framework_probe)
    finally:
        volume.close()

    with boot("framework-shim") as guest:
        pointer = desktop(guest)
        start = len(guest.log())
        pointer.desktop(12005, True, settle=False)
        guest.wait("M8_JOB_DONE", start, 180)
        pointer.drain()
        shim_state, shim_message, shim_output = output(guest)
        assert shim_state[0] == 2 and shim_state[2] == 0, (
            shim_state, shim_message, shim_output)
        assert any(marker + 'image: mscoree.dll' in shim_output for marker in ('Mapped PE ', 'Mapped original ')), shim_output
        (out / "framework-serial.log").write_text(guest.log(), encoding="utf-8")

    framework_binary = (compiler.parent / "mscoreei.dll").read_bytes()

    def provision_framework(volume, root):
        framework_dir = root + "/System"
        for segment in ("Microsoft.NET", "Framework64", "v4.0.30319"):
            volume.mkdir(framework_dir)
            framework_dir += "/" + segment
        volume.mkdir(framework_dir)
        if "--framework-system-shim" in sys.argv or runtime_system_files:
            system = root + "/System/System32"
            volume.mkdir(system)
            if "--framework-system-shim" in sys.argv:
                volume.put(system + "/mscoree.dll", framework_shim)
            for name, binary in runtime_system_files.items():
                volume.put(system + "/" + name, binary)
        if runtime_files:
            assert hashlib.sha256(framework_binary).hexdigest() == (
                "836ae4528b1ad06b2f1b79cc47b3c1966cde6f7a05bb1f3447cd358e9486ec47"), (
                    "The engine IAT trace requires the recorded Framework engine shim")
        volume.put(framework_dir + "/mscoreei.dll", framework_binary)
        for name, binary in runtime_files.items():
            volume.put(framework_dir + "/" + name, binary)
        if machine_config is not None:
            volume.mkdir(framework_dir + "/Config")
            volume.put(framework_dir + "/Config/machine.config", machine_config)
        if gac_core is not None:
            gac_dir = root + "/System/Microsoft.NET"
            for part in gac_identity.parts[:-1]:
                gac_dir += "/" + part
                volume.mkdir(gac_dir)
            volume.put(gac_dir + "/" + gac_identity.name, gac_core)

    volume = StoppedDisk(disk, library())
    try:
        provision_framework(volume, product)
        volume.put(product + "/7z.exe", hosting_probe)
    finally:
        volume.close()

    with boot("framework-hosting") as guest:
        pointer = desktop(guest)
        start = len(guest.log())
        pointer.desktop(12005, True, settle=False)
        deadline = time.monotonic() + 180
        while time.monotonic() < deadline:
            if any(line in guest.log()[start:] for line in ("M8_JOB_DONE", "M8_JOB_FAILED")):
                break
            time.sleep(.1)
        else:
            raise TimeoutError("Framework hosting did not exit")
        pointer.drain()
        host_state, host_message, host_output = output(guest)
        assert "M1411_FRAMEWORK_PATH_READ_PASS" in host_output, host_output
        assert "M1411_CLR_CREATE_INSTANCE_ENTER" in host_output, (host_state, host_message, host_output)
        assert "caller=0x0000000110026310" not in host_output, host_output
        (out / "hosting-serial.log").write_text(guest.log(), encoding="utf-8")

    volume = StoppedDisk(disk, library())
    try:
        # Seed the stopped test image as an installation receipt. Running apps
        # retain the existing restriction against machine-registry writes.
        provision_registry(volume, product, "--framework-policy" in sys.argv)
        volume.put(product + "/7z.exe", registry_probe)
    finally:
        volume.close()

    assert hashlib.sha256(framework_shim).hexdigest() == (
        "07f1ea065c452d37da2ad56ce505184e41947c42a560d8235276e0fb8b758701"), (
            "The IAT trace offsets require the recorded Windows Framework shim")
    registry_timed_out = False
    with boot("framework-registry") as guest:
        pointer = desktop(guest)
        start = len(guest.log())
        pointer.desktop(12005, True, settle=False)
        deadline = time.monotonic() + 180
        while time.monotonic() < deadline:
            if any(line in guest.log()[start:] for line in ("M8_JOB_DONE", "M8_JOB_FAILED")):
                break
            time.sleep(.1)
        else:
            registry_timed_out = True
        if not registry_timed_out:
            pointer.drain()
        registry_state, registry_message, registry_output = output(guest)
        (out / "framework-registry-serial.log").write_text(guest.log(), encoding="utf-8")
        assert "M1411_PRIVATE_FRAMEWORK_INSTALL_ROOT_PASS" in registry_output, (
            registry_state, registry_message, registry_output)
        assert "Invalid frame establishment operation." not in registry_output, registry_output
        assert "SHLWAPI.dll symbol: UrlIsW" not in registry_output, registry_output

    notify_dll, notify_app = notification_probe(out)
    volume = StoppedDisk(disk, library())
    try:
        for name in ("NoThreadCallbacks.dll", "ThreadCallbacks.dll", "ComFixture.dll"):
            volume.put(product + "/" + name, notify_dll)
        volume.put(product + "/ComFixture.tlb", typelib_probe(out))
        volume.put(product + "/7z.exe", notify_app)
        volume.put(product + "/service-probe.exe", notify_app)
        volume.put(product + "/com-server.exe", notify_app)
        graphs = {
            "DependencyGood": "x64 1.2.3.4 DependencyMiddle.dll",
            "DependencyMiddle": "x64 1.2.3.4 DependencyLeaf.dll",
            "DependencyBadVersion": "x64 9.2.3.4 DependencyLeaf.dll",
            "DependencyBadArch": "x86 1.2.3.4 DependencyLeaf.dll",
            "DependencyCycle": "x64 1.2.3.4 DependencyCycle.dll",
            "DependencyMissing": "x64 1.2.3.4 AbsentDependency.dll",
            "DependencyOptional": "?x64 1.2.3.4 AbsentDependency.dll",
        }
        volume.put(product + "/DependencyLeaf.dll", notify_dll)
        for name, spec in graphs.items():
            volume.put(product + "/" + name + ".dll", notify_dll)
            volume.put(product + "/" + name + ".dll.deps", (spec + "\n").encode("ascii"))
    finally:
        volume.close()

    with boot("dll-notifications") as guest:
        pointer = desktop(guest)
        start = len(guest.log())
        pointer.desktop(12005, True, settle=False)
        guest.wait("M8_JOB_DONE", start, 180)
        pointer.drain()
        notify_state, notify_message, notify_output = output(guest)
        assert notify_state[0] == 2 and notify_state[2] == 0, (
            notify_state, notify_message, notify_output)
        assert "M1411_INSTRUCTION_CACHE_AND_PROCESS_APIS_PASS" in notify_output, notify_output
        assert "M1411_LOCAL_COM_BROKER_PASS" in notify_output, notify_output
        assert "M1411_PRIVATE_DEPENDENCY_GRAPH_PASS" in notify_output, notify_output
        assert "M1411_LOCAL_COM_CLASS_REGISTRATION_PASS" in notify_output, notify_output
        assert "M1411_PRIVATE_COM_ACTIVATION_PASS" in notify_output, notify_output
        assert "M1411_PRIVATE_SCM_REGISTRATION_PASS" in notify_output, notify_output
        assert "M1411_PRIVATE_SCM_DISPATCH_PASS" in notify_output, notify_output
        assert "M1411_PRIVATE_WINRT_ACTIVATION_PASS" in notify_output, notify_output
        assert "M1411_STACK_GUARANTEE_OVERFLOW_HANDLED" in notify_output, notify_output
        assert "CP: \u00e9 \U0001f600" in notify_output, notify_output
        (out / "notify-serial.log").write_text(guest.log(), encoding="utf-8")

    volume = StoppedDisk(disk, library())
    try:
        volume.put(product + "/dependency-window.exe", notify_app)
    finally:
        volume.close()
    with boot("dependency-window") as guest:
        pointer = desktop(guest)
        pointer.desktop(12208, True)
        pointer.desktop(12200, True)
        pointer.desktop(12301, True)
        entry = f.entries(guest)[product + "/dependency-window.exe"]["index"]
        for _ in range(128):
            if any(control[5] == 55000 + entry for control in f.controls(guest)):
                pointer.desktop(55000 + entry, True)
                break
            pointer.desktop(54023, True)
        else:
            raise AssertionError("Missing dependency window fixture in the native picker")
        start = len(guest.log())
        pointer.desktop(54011, True, settle=False)
        deadline = time.monotonic() + 30
        while time.monotonic() < deadline:
            if "M1411_DEPENDENCY_WINDOW_READY" in output(guest)[2]:
                break
            time.sleep(.1)
        else:
            raise AssertionError(output(guest))
        assert "M1411_PRIVATE_DEPENDENCY_GRAPH_PASS" not in output(guest)[2]
        c.key(guest, "ret")
        guest.wait("M8_JOB_DONE", start, 90)
        pointer.drain()
        dependency_window_output = output(guest)[2]
        assert "M1411_PRIVATE_DEPENDENCY_GRAPH_PASS" in dependency_window_output, dependency_window_output

    pair = None
    def assembly_cache(entries, root):
        prefix = root + "/.Engacer/Assembly/"
        return {path: entry["size"] for path, entry in entries.items()
                if path.startswith(prefix) and entry["size"]}

    mixed_pair = "--mixed-runtime-pair" in sys.argv
    if "--framework-pair" in sys.argv or mixed_pair:
        assert managed_method and runtime_files and registry_state[2] == 0
        second = "/Applications/Windows/{A23B657D-838B-4C9B-8F9D-386E50C1A76B}"
        package = "npp.8.9.9.1.Installer.x64.msi"
        download = "/Users/Owner/Downloads/" + package
        volume_lib = library()

        def select(guest, pointer, path):
            row = f.entries(guest)[path]["index"]
            for _ in range(128):
                if any(control[5] == 55000 + row for control in f.controls(guest)):
                    pointer.desktop(55000 + row, True)
                    return
                pointer.desktop(54023, True)
            raise AssertionError("Picker path missing: " + path)

        def action(guest, pointer, control, expected_exit=0, timeout=300):
            start = len(guest.log())
            pointer.desktop(control, True, settle=False)
            deadline = time.monotonic() + timeout
            while time.monotonic() < deadline:
                log = guest.log()[start:]
                if "M8_JOB_FAILED" in log or "M8_JOB_DONE" in log:
                    break
                time.sleep(.1)
            else:
                raise TimeoutError(guest.log()[start:][-1500:])
            pointer.drain()
            status, message, console = output(guest)
            assert status[2] == expected_exit, (status, message, console)
            return console

        def choose_product(guest, pointer, root):
            pointer.desktop(12208, True)
            entries = f.entries(guest)
            roots = sorted((path for path in (product, second) if path in entries),
                           key=lambda path: entries[path]["index"])
            pointer.desktop(12200 + roots.index(root), True)

        def run_managed(guest, pointer, root):
            choose_product(guest, pointer, root)
            pointer.desktop(12301, True)
            select(guest, pointer, root + "/framework-probe.exe")
            console = action(guest, pointer, 54011)
            assert "M1411_MANAGED_METHOD_PASS" in console, console
            return console

        def run_service(guest, pointer, root, persisted):
            choose_product(guest, pointer, root)
            pointer.desktop(12301, True)
            leaf = "service-reopen.exe" if persisted else "service-client.exe"
            select(guest, pointer, root + "/" + leaf)
            console = action(guest, pointer, 54011)
            assert console.count("M1411_PRIVATE_SCM_DISPATCH_PASS") == 2, console
            assert "M1411_PRIVATE_SCM_REGISTRATION_PASS" in console, console
            assert "M1411_LOCAL_COM_BROKER_PASS" in console, console
            return console

        def run_background_service(guest, pointer, root, verb):
            choose_product(guest, pointer, root)
            pointer.desktop(12301, True)
            select(guest, pointer, root + "/service-" + verb + ".exe")
            console = action(guest, pointer, 54011)
            marker = "M1411_BACKGROUND_SERVICE_STARTED" if verb == "start" else "M1411_BACKGROUND_SERVICE_STOPPED"
            assert marker in console, console
            return console

        def run_second(guest, pointer):
            if not mixed_pair:
                return run_managed(guest, pointer, second)
            choose_product(guest, pointer, second)
            pointer.desktop(12301, True)
            select(guest, pointer, second + "/DotnetProbe.exe")
            console = action(guest, pointer, 54011, 37)
            assert "M1411_MODERN_DOTNET_PASS" in console, console
            assert any(marker + 'image: PrivateNative.dll ' in console for marker in ('Mapped PE ', 'Mapped original ')), console
            assert "M1410_NATIVE_I386_THUNK_PASS" in console, console
            return console

        volume = StoppedDisk(disk, volume_lib)
        try:
            package_path = Path(os.environ["LOCALAPPDATA"]) / "EngacerOS/Research/M14/0" / package
            volume.put(download, package_path.read_bytes())
        finally:
            volume.close()
        with boot("framework-pair-install") as guest:
            pointer = desktop(guest)
            pointer.desktop(12013, True)
            assert c.flag(guest, "picker12") == 9
            pointer.desktop(54019, True)
            c.key(guest, "ctrl", "a")
            c.type_text(guest, "/Users/Owner/Downloads")
            c.key(guest, "ret")
            pointer.drain()
            select(guest, pointer, download)
            pointer.desktop(54011, True)
            assert "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" in action(guest, pointer, 12000)
            pointer.desktop(12001, True)
            action(guest, pointer, 12003, timeout=600)
            assert second + "/product.bin" in f.entries(guest)
        volume = StoppedDisk(disk, volume_lib)
        try:
            volume.put(product + "/framework-probe.exe", registry_probe)
            for root in (product, second):
                for leaf in ("service-probe.exe", "service-client.exe", "service-reopen.exe", "service-start.exe",
                             "service-stop.exe", "com-server.exe"):
                    volume.put(root + "/" + leaf, notify_app)
                volume.put(root + "/ComFixture.dll", notify_dll)
            if mixed_pair:
                modern = stage / "modern-dotnet"
                proof = json.loads((modern / "results.json").read_text(encoding="utf-8"))
                payload = modern / "payload"
                assert proof["passed"] and proof["build_id"] == meta["build_id"]
                for filename, key in (("DotnetProbe.exe", "apphost_sha256"),
                                      ("PrivateNative.dll", "private_native_sha256"),
                                      ("helper32.exe", "x86_helper_sha256")):
                    assert hashlib.sha256((payload / filename).read_bytes()).hexdigest() == proof[key]
                crt = tuple(Path(os.environ["WINDIR"]) / "System32" / name
                            for name in proof["crt_sha256"])
                provision_modern_runtime(volume, second, payload, proof["framework_version"], crt)
            else:
                provision_framework(volume, second)
                provision_registry(volume, second, "--framework-policy" in sys.argv)
                volume.put(second + "/mscoree.dll", framework_shim)
                volume.put(second + "/Managed.dll", dll)
                volume.put(second + "/framework-probe.exe", registry_probe)
        finally:
            volume.close()
        with boot("framework-pair-run") as guest:
            pointer = desktop(guest)
            pair = {"app_a": run_managed(guest, pointer, product),
                    "app_b": run_second(guest, pointer)}
            if not mixed_pair:
                entries = f.entries(guest)
                caches = {root: assembly_cache(entries, root) for root in (product, second)}
                for cache in caches.values():
                    assert any("/dl3/" in path and path.endswith("/Managed.dll")
                               for path in cache), cache
                pair["assembly_cache_before_removal"] = caches
            pair["app_a_service"] = run_service(guest, pointer, product, True)
            pair["app_b_service"] = run_service(guest, pointer, second, False)
            drain_idle = pointer.drain
            def drain_edges():
                deadline = time.monotonic() + 30
                while time.monotonic() < deadline:
                    if (not ui.integer(guest, "mouse_dirty", True)
                            and ui.integer(guest, "mouse_head11", True) == ui.integer(guest, "mouse_tail11", True)
                            and ui.integer(guest, "head", True) == ui.integer(guest, "tail", True)):
                        return
                    time.sleep(.025)
                raise TimeoutError("Guest did not consume its queued input")
            pointer.drain = drain_edges
            try:
                pair["simultaneous_services"] = [
                    run_background_service(guest, pointer, product, "start"),
                    run_background_service(guest, pointer, second, "start"),
                    run_background_service(guest, pointer, product, "stop"),
                    run_background_service(guest, pointer, second, "stop"),
                ]
            finally:
                pointer.drain = drain_idle
            choose_product(guest, pointer, product)
            pointer.desktop(12002, True)
            action(guest, pointer, 12003, timeout=600)
            assert not any(path == product or path.startswith(product + "/") for path in f.entries(guest))
        with boot("framework-pair-reboot") as guest:
            pointer = desktop(guest)
            if not mixed_pair:
                entries = f.entries(guest)
                assert not assembly_cache(entries, product)
                survivor = assembly_cache(entries, second)
                assert survivor == caches[second], (survivor, caches[second])
                pair["assembly_cache_after_removal_and_reboot"] = survivor
            pair["app_b_after_removal_and_reboot"] = run_second(guest, pointer)
            pair["app_b_service_after_removal_and_reboot"] = run_service(guest, pointer, second, True)

    report = {"passed": True, "source_commit": meta["source_commit"], "build_id": meta["build_id"],
              "iso_sha256": meta["artifacts"][ARTIFACT + ".iso"]["sha256"],
              "observer_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
              "fixture_sha256": hashlib.sha256(data).hexdigest(), "windows_exit_status": 37,
              "inspection": inspection,
              "execution_status": state[2], "execution_message": message, "execution_output": execution,
              "malformed_directory_message": invalid_message,
              "optional_probe_output": optional_output,
              "framework_shim_sha256": hashlib.sha256(framework_shim).hexdigest(),
              "framework_shim_attach_status": shim_state[2],
              "framework_shim_output": shim_output,
              "framework_runtime_file_sha256": hashlib.sha256(framework_binary).hexdigest(),
              "framework_hosting_exit_status": host_state[2],
              "framework_hosting_output": host_output,
              "framework_policy_seeded": "--framework-policy" in sys.argv,
              "framework_environment_selected": "--framework-env" in sys.argv,
              "framework_registry_exit_status": None if registry_timed_out else registry_state[2],
              "framework_registry_timed_out": registry_timed_out,
              "framework_registry_qemu_cpu": framework_cpu,
              "framework_registry_output": registry_output,
              "framework_runtime_start_requested": "--framework-start" in sys.argv,
              "framework_system_shim": "--framework-system-shim" in sys.argv,
              "framework_runtime_files": {name: hashlib.sha256(binary).hexdigest()
                                          for name, binary in runtime_files.items()},
              "framework_runtime_system_files": {
                  name: hashlib.sha256(binary).hexdigest()
                  for name, binary in runtime_system_files.items()
              },
              "windows_hosting_output": windows_hosting_output,
              "thread_notification_output": notify_output,
              "dependency_window_output": dependency_window_output}
    if machine_config is not None:
        report["framework_machine_config_sha256"] = hashlib.sha256(machine_config).hexdigest()
    if gac_core is not None:
        report["framework_private_gac"] = {gac_identity.as_posix(): hashlib.sha256(gac_core).hexdigest()}
    if managed_method:
        report["managed_method_passed"] = (
            not registry_timed_out and registry_state[2] == 0 and
            "M1411_MANAGED_METHOD_PASS" in registry_output)
        report["passed"] = report["managed_method_passed"]
    if pair is not None:
        report["mixed_runtime_pair" if mixed_pair else "framework_pair"] = pair
    result = json.dumps(report, indent=2) + "\n"
    (out / "results.json").write_text(result, encoding="utf-8")
    print(result, end="")
    if registry_timed_out:
        raise TimeoutError("Private Framework invocation timed out. The report includes live guest output.")
    if managed_method and not report["managed_method_passed"]:
        raise AssertionError((registry_state, registry_message, registry_output))


if __name__ == "__main__":
    main()
