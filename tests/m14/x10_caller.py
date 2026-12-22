"""Build the test-only Windows x64 process launcher."""
from pathlib import Path
from tempfile import TemporaryDirectory
from m1 import command, pinned_tools


def compile_driver(probe=False):
    tools=pinned_tools()
    with TemporaryDirectory() as tmp:
        d=Path(tmp)
        imports="ExitProcess GetLastError CreateProcessW WaitForSingleObject GetExitCodeProcess CloseHandle"
        if probe:imports="ExitProcess LoadLibraryW GetProcAddress CreateFileW CloseHandle IsValidLocale IsValidLocaleName CreateSemaphoreA WaitForSingleObject ReleaseSemaphore"
        if probe=="refusal":imports="ExitProcess GetModuleHandleW GetProcAddress UnavailableProbeOperation"
        (d/"k.def").write_text("LIBRARY kernel32.dll\nEXPORTS\n"+imports.replace(" ","\n")+"\n")
        command([tools["lld-link"],"/lib","/machine:x64","/def:"+str(d/"k.def"),"/out:"+str(d/"k.lib")])
        command([tools["clang"],"--target=x86_64-pc-windows-msvc","-O2","-ffreestanding","-fno-builtin",
                 "-fno-stack-protector","-mno-stack-arg-probe","-I",d,"-c",
                 Path(__file__).with_name("x10_refusal.c" if probe=="refusal" else "x10_api.c" if probe else "x10_driver.c"),"-o",d/"run.obj"])
        command([tools["lld-link"],"/nodefaultlib","/timestamp:0","/subsystem:console","/manifest:no",
                 "/entry:entry","/dynamicbase","/fixed:no","/out:"+str(d/"run.exe"),d/"run.obj",d/"k.lib"])
        return (d/"run.exe").read_bytes()
