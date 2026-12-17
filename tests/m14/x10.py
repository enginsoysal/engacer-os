"""Exercise CMake review and installation on a disposable disk."""
import json
import os
from pathlib import Path
import struct
import sys
import time

if not __debug__:raise RuntimeError("Enable VM assertions")
os.environ["ENGACER12_IMAGE"]="EngacerOS-M14LOCAL"
sys.path.insert(0,str(Path.cwd()/"tests/m14"))
from local_build import verify, require, digest
from helper261204_baseline_qemu import A, StoppedDisk, library, front, task, ui, files, desktop
from lumen_qemu import install, shot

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
    require(phase=="cmake","phase")
    exercise()
require(verify()==media,"media changed")
print(phase,"complete")
