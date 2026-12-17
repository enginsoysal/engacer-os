"""Exercise CMake review and installation on a disposable disk."""
import json
import os
from pathlib import Path
import struct
import sys
import time, secrets
from tempfile import TemporaryDirectory
from x10_disk import verify_install, catalog, read

if not __debug__:raise RuntimeError("Enable VM assertions")
os.environ["ENGACER12_IMAGE"]="EngacerOS-M14LOCAL"
sys.path.insert(0,str(Path.cwd()/"tests/m14"))
from local_build import verify, require, digest
from helper261204_baseline_qemu import choose_file, StoppedDisk, library, front, task, ui, files, desktop
from lumen_qemu import install, shot
from m1 import command,pinned_tools

out=Path(os.environ["X10"]).resolve()
desktop.c.OUT=out
media=verify()

out.mkdir(parents=True,exist_ok=True)
phase=sys.argv[1]
downloads="/Users/Owner/Downloads"
def save(name,row):
    (out/(name+".json")).write_bytes((json.dumps(row,indent=2)+"\n").encode())


def boot(name):
    vm=ui.guest(work/name,disk,media="installed",ready="M7_DESKTOP_READY",ram=512,
                extra=["-cpu","max,x2apic=off,rdrand=on"])
    ui.s.normal_boot(vm)
    require(not any(".iso" in s.lower() for s in vm.args),"unexpected ISO")
    return vm


def trace(g,name):
    text=g.log()
    require("M7_DESKTOP_READY build="+media["build_id"] in text,"build mismatch")
    (out/(name+".txt")).write_bytes(("\n".join(l.rstrip() for l in text.splitlines())+"\n").encode())
    return [s for s in text.splitlines() if s.startswith(("M8_CPL3_CREATED","M8_JOB_","M7_DESKTOP_READY"))]


def exercise():
    path=Path(os.environ["CMAKE_MSI"])
    data=path.read_bytes()
    sha=digest(data)
    require(sha=="0041a25845bc8c399b42d20f836616cb0b7020a8605348c089563bbc0c023356","original CMake x64 required")
    target=downloads+"/"+path.name
    vol=StoppedDisk(disk,library())
    try:vol.put(target,data)
    finally:vol.close()
    require(ui.s.s.document(disk,target,len(data))==data,"input mismatch")
    row=dict(media,sha256=sha,)
    with boot("review") as g:
        p=ui.Pointer(g)
        front(g,p)
        desktop.close_all(g,p)
        desktop.launch(g,p,"files",1)
        files.visit(g,p,downloads)
        require(not any(k.endswith("/bin/cmake.exe") for k in files.entries(g)),"preinstalled")
        at=len(g.log())
        files.double(g,p,files.item(g,p,path.name))
        g.wait("M8_CPL3_CREATED",at,45)
        deadline=time.monotonic()+420
        while time.monotonic()<deadline:
            log=g.log()[at:]
            if "M8_JOB_DONE" in log or "M8_JOB_FAILED" in log:break
            time.sleep(.2)
        else:raise TimeoutError(log[-800:])
        p.drain()
        raw=ui.memory(g,ui.symbol("info8",installed=True)[0],496+16384)
        row["message"]=raw[304:496].split(b"\0")[0].decode(errors="replace")
        row["output"]=raw[496:].split(b"\0")[0].decode(errors="replace")
        row["buttons"]=[c[5] for c in files.controls(g) if 12000<=c[5]<12400]
        row["review"]=trace(g,phase)
        save(phase,row)
        print(row["message"],row["output"][-550:],row["buttons"],flush=True)
        shot(g,out,phase)
        require("M8_JOB_DONE" in log and 12003 in row["buttons"],"review refused")
        require("Selected original files: 9115 " in row["output"],"file count")
        try:
            row["install_output"]=task(g,p,12003,timeout=3600)
        finally:
            row["install_log"]=trace(g,phase+"-install")
            save(phase,row)
            shot(g,out,"install-result")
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


def generate(probe=False):
    identity=verify_install(disk)
    root=identity["root"]
    docs="/Users/Owner/Documents"
    token="Probe"+secrets.token_hex(8)
    project=("cmake_minimum_required(VERSION 3.20)\nproject("+token+" LANGUAGES NONE)\n"
             "add_custom_target("+token+"Target ALL COMMAND \"${CMAKE_COMMAND}\" -E echo "+token+")\n")
    binary=compile_driver(probe)
    with disk.open("rb") as f:
        _,entries=catalog(f)
        require(not any(k.startswith(docs+"/result") for k in entries),"existing output")
    vol=StoppedDisk(disk,library())
    try:
        if not probe:
            make_binary=Path(os.environ["MAKE_EXE"]).read_bytes()
            require(digest(make_binary)=="871a26336889f43cb0b980a2d175f029e2e49958870976f7fd262218673c99d2","original GNU Make required")
            vol.put(root+"/mingw32-make.exe",make_binary)
        vol.put(root+"/driver.exe",binary)
        vol.mkdir(docs+"/fixture")
        vol.put(docs+"/fixture/CMakeLists.txt",project.encode())
    finally:vol.close()
    row=dict(media,installed=identity,project=project,caller=digest(binary))
    label="refusal" if probe=="refusal" else "api" if probe else "cold"
    key=label if probe else "generate"
    save(key,row)
    with boot(label) as g:
        p=ui.Pointer(g)
        front(g,p)
        p.desktop(12208,True)
        p.desktop(12200,True)
        p.desktop(12301,True)
        choose_file(g,p,root+"/driver.exe")
        try:
            row["output"]=task(g,p,54011,timeout=600)
        except AssertionError as error:
            row["error"]=str(error)
            if probe!="refusal":raise
            require("Unavailable on call: kernel32.dll!UnavailableProbeOperation" in str(error)
                    and "Required Windows API is unavailable" in str(error),"unexpected refusal")
        else:
            require(probe!="refusal","unavailable API returned")
        finally:
            row["trace"]=trace(g,label)
            shot(g,out,label)
            save(key,row)
    if probe:return
    require("M142_CHILD_EXIT" in (out/"cold.txt").read_text(),"no child exit")
    row["make_tool"]=digest(make_binary)
    with disk.open("rb") as f:
        _,entries=catalog(f)
        for name,expected in [("Makefile",token+"Target:"),("CMakeCache.txt","CMAKE_PROJECT_NAME:STATIC="+token)]:
            data=read(f,entries[docs+"/result/"+name])
            require(expected.encode() in data,name)
            row[name]=digest(data)
            (out/name).write_bytes(data)
    save(key,row)

if phase=="setup":
    work=ui.q.new_work("x10")
    disk=ui.q.sparse_disk(work/"owned.img",2*1024**3)
    report=dict(media)
    install(work,disk,out,report)
    save("results",report)
    (out/"work").write_text(str(work))
else:
    require(json.loads((out/"results.json").read_bytes())["media"]==media["media"],"wrong media")
    work=Path((out/"work").read_text())
    disk=work/"owned.img"
    if phase in ("api","refusal","generate"):
        # Keep the original install untouched. Each trial starts from the same
        # stopped guest image, with independently compared full-disk hashes.
        from x10_clone import copy_sparse
        work,disk,proof=copy_sparse(disk,"x10")
        save(phase+"-clone",proof)
    if phase=="cmake":
        exercise()
        save("installed",verify_install(disk))
    elif phase=="generate":generate()
    elif phase in ("api","refusal"):generate(phase)
    else:raise ValueError(phase)
require(verify()==media,"media changed")
print(phase,"complete")
