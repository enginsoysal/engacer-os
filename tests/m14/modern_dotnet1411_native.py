"""Exercise the original AMD64 .NET apphost and a private framework tree."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess

from managed1411_native import ROOT, StoppedDisk, c, clone, library, output, t, ui
from x86_build1410 import build as build_x86


def main():
    stage = ROOT / "build/m14-native/stage11"
    out = stage / "modern-dotnet"
    project = out / "source"
    payload = out / "payload"
    project.mkdir(parents=True, exist_ok=True)
    payload.mkdir(parents=True, exist_ok=True)
    (project / "DotnetProbe.csproj").write_text(
        '<Project Sdk="Microsoft.NET.Sdk"><PropertyGroup>'
        '<OutputType>Exe</OutputType><TargetFramework>net8.0</TargetFramework>'
        '<PlatformTarget>x64</PlatformTarget><NuGetAudit>false</NuGetAudit>'
        '</PropertyGroup></Project>', encoding="utf-8")
    (project / "Program.cs").write_text(
        'using System.Runtime.InteropServices;\n'
        'string helper = System.IO.Path.Combine(System.AppContext.BaseDirectory, "helper32.exe");\n'
        'int answer = PrivateAnswer(helper);\n'
        'if (answer != 37) return 1;\n'
        'System.Console.WriteLine("M1411_MODERN_DOTNET_PASS"); return answer;\n'
        '[DllImport("PrivateNative.dll", ExactSpelling = true, CharSet = CharSet.Unicode)]\n'
        'static extern int PrivateAnswer(string helper);\n', encoding="utf-8")
    subprocess.run(["dotnet", "publish", str(project), "--no-self-contained", "-o", str(payload)],
                   check=True)
    native_source = project / "PrivateNative.c"
    native_object = project / "PrivateNative.obj"
    native_dll = payload / "PrivateNative.dll"
    native_source.write_text(
        (Path(__file__).with_name("x86_parent1410.c").read_text().split("static void run(", 1)[0]
         + 'static int answer = 37;\n'
         + 'static int *volatile private_value = &answer;\n'
         + '__declspec(dllexport) int PrivateAnswer(const W *helper) {\n'
         + ' Startup startup; Process process; unsigned status;\n'
         + ' for(unsigned i=0;i<sizeof(startup);++i)((volatile char*)&startup)[i]=0;\n'
         + ' startup.size=sizeof(startup);\n'
         + ' if(!CreateProcessW(helper,0,0,0,0,0,0,0,&startup,&process))return 2;\n'
         + ' int success=WaitForSingleObject(process.process,30000)==0 &&\n'
         + '  GetExitCodeProcess(process.process,&status) && status==0;\n'
         + ' CloseHandle(process.thread); CloseHandle(process.process);\n'
         + ' return success?*private_value:3;\n'
         + '}\n'),
        encoding="utf-8")
    subprocess.run(["clang", "--target=x86_64-pc-windows-msvc", "-O2", "-c",
                    str(native_source), "-o", str(native_object)], check=True)
    helper_build = build_x86()
    helper = payload / "helper32.exe"
    shutil.copyfile(helper_build / helper.name, helper)
    subprocess.run(["lld-link", "/dll", "/noentry", "/nodefaultlib", "/timestamp:0",
                    f"/out:{native_dll}", str(native_object), str(helper_build / "kernel32-x64.lib")], check=True)

    dotnet = Path(shutil.which("dotnet")).parent
    framework_root = dotnet / "shared/Microsoft.NETCore.App"
    version = max((entry.name for entry in framework_root.iterdir() if entry.name.startswith("8.0.")),
                  key=lambda label: tuple(map(int, label.split("."))))
    host = dotnet / "host/fxr" / version / "hostfxr.dll"
    shutil.copyfile(host, payload / host.name)
    framework = payload / "shared/Microsoft.NETCore.App" / version
    shutil.copytree(framework_root / version, framework, dirs_exist_ok=True)
    system = Path(os.environ["WINDIR"]) / "System32"
    crt = tuple(system / name for name in ("ucrtbase.dll", "vcruntime140.dll", "vcruntime140_1.dll", "msvcp140.dll"))
    reference = subprocess.run([str(payload / "DotnetProbe.exe")], capture_output=True, text=True)
    assert reference.returncode == 37 and "M1411_MODERN_DOTNET_PASS" in reference.stdout, reference.stderr

    manifest = json.loads(ui.manifest_path12().read_text(encoding="utf-8"))
    baseline = json.loads((stage / "compact/results.json").read_text(encoding="utf-8"))
    assert baseline["passed"] and baseline["build_id"] == manifest["build_id"]
    baseline_disk = (Path(os.environ["LOCALAPPDATA"]) / "EngineOS/Tests/M6/m141-stage11-compact"
                     / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, baseline_disk, "m1411-modern-dotnet")
    root = "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"

    def boot(name):
        guest = ui.guest(work / name, disk, media="installed", ready="M7_DESKTOP_READY",
                         resolution=(1920, 1080), ram=512,
                         extra=["-cpu", "max,x2apic=off,rdrand=on"])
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
    disk_volume = StoppedDisk(disk, library())
    try:
        disk_volume.mkdir(root + "/System")
        disk_volume.mkdir(root + "/System/System32")
        for runtime in crt:
            disk_volume.put(root + "/System/System32/" + runtime.name, runtime.read_bytes())
        for directory in (payload / "shared", framework.parent, framework):
            disk_volume.mkdir(root + "/" + directory.relative_to(payload).as_posix())
        for item in sorted(payload.iterdir()):
            if item.suffix in (".dll", ".json"):
                disk_volume.put(root + "/" + item.name, item.read_bytes())
        for item in sorted(framework.iterdir()):
            if item.is_file() and len(item.name) <= 63:
                disk_volume.put(root + "/" + item.relative_to(payload).as_posix(), item.read_bytes())
        disk_volume.put(root + "/" + helper.name, helper.read_bytes())
        disk_volume.put(root + "/7z.exe", (payload / "DotnetProbe.exe").read_bytes())
    finally:
        disk_volume.close()

    with boot("activate") as guest:
        pointer = front(guest)
        start = len(guest.log())
        pointer.desktop(12005, True, settle=False)
        guest.wait("M142_ROOT_EXIT", start, 240)
        pointer.drain()
        state, message, console = output(guest)
        (out / "serial.log").write_text(guest.log(), encoding="utf-8")
    report = {
        "passed": (state[2] == 37 and "M1411_MODERN_DOTNET_PASS" in console
                   and any(marker + 'image: PrivateNative.dll ' in console for marker in ('Mapped PE ', 'Mapped original '))),
        "build_id": manifest["build_id"],
        "iso_sha256": baseline["iso_sha256"],
        "framework_version": version,
        "apphost_sha256": hashlib.sha256((payload / "DotnetProbe.exe").read_bytes()).hexdigest(),
        "x86_helper_sha256": hashlib.sha256(helper.read_bytes()).hexdigest(),
        "private_native_sha256": hashlib.sha256(native_dll.read_bytes()).hexdigest(),
        "hostfxr_sha256": hashlib.sha256(host.read_bytes()).hexdigest(),
        "crt_sha256": {item.name: hashlib.sha256(item.read_bytes()).hexdigest() for item in crt},
        "windows_exit_status": reference.returncode,
        "guest_exit_status": state[2],
        "guest_message": message,
        "guest_output": console,
    }
    result = json.dumps(report, indent=2) + "\n"
    (out / "results.json").write_text(result, encoding="utf-8")
    print(result, end="")
    assert report["passed"], "Original modern .NET execution remains incomplete"


if __name__ == "__main__":
    main()
