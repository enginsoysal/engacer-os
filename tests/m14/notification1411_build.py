"""Build the native notification and background-service PE fixtures."""
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]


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
