"""Verify the original CMake review and differential MSI property effects on stock media."""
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

out=Path(os.environ["X09"]).resolve()
desktop.c.OUT=out
media=verify()
inputs=json.loads((out/"inputs.json").read_text(encoding="utf-8-sig"))
downloads="/Users/Owner/Downloads"
help_path=A+"/7-zip.chm"
phase=sys.argv[1]


def save(name,row):
    (out/(name+".json")).write_bytes((json.dumps(row,indent=2)+"\n").encode())


def copy_sparse(source,suite):
    """Hash holes as zeroes without reading unallocated host regions."""
    import hashlib
    import re
    import subprocess
    size=source.stat().st_size
    folder=ui.q.new_work(suite)
    target=ui.q.sparse_disk(folder/"owned.img",size)
    def transfer(path,output=None):
        ranges=subprocess.check_output(["fsutil","sparse","queryrange",str(path)],
                                        creationflags=subprocess.CREATE_NO_WINDOW)
        spans=re.findall(rb"0x([0-9a-fA-F]+)\s+[^0\r\n]*0x([0-9a-fA-F]+)",ranges)
        require(spans,"No allocated ranges")
        h=hashlib.sha256()
        zeros=bytes(1024**2)
        pos=0
        with path.open("rb") as stream:
            for start,n in [(int(a,16),int(b,16)) for a,b in spans]+[(size,0)]:
                require(pos<=start<=size and n<=size-start,"Invalid sparse ranges")
                while pos<start:
                    length=min(start-pos,len(zeros))
                    h.update(zeros[:length])
                    pos+=length
                stream.seek(start)
                if output:output.seek(start)
                while n:
                    data=stream.read(min(n,len(zeros)))
                    require(data,"short read")
                    h.update(data)
                    if output:output.write(data)
                    n-=len(data)
                    pos+=len(data)
        return h.hexdigest()
    with target.open("r+b") as dst:
        original=transfer(source,dst)
    copied=transfer(target)
    require(original==copied,"clone changed")
    return folder,target,dict(source_sha256=original,clone_sha256=copied,logical_bytes=size,
                              allocated_bytes=ui.module('work9',ui.ROOT/'tests/m6/workspace.py').allocated(target))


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
    valid=phase in ("include","exclude")
    path=Path(os.environ["CMAKE_MSI"]) if phase=="cmake" else out/(phase+".msi")
    data=path.read_bytes()
    sha=digest(data)
    require(sha==(inputs["cmake_sha256"] if phase=="cmake" else inputs["packages"][phase]["sha256"]),"input changed")
    target=downloads+"/"+path.name
    vol=StoppedDisk(disk,library())
    try:vol.put(target,data)
    finally:vol.close()
    require(ui.s.s.document(disk,target,len(data))==data,"input mismatch")
    row=dict(media,sha256=sha,clone=identity)
    with boot("review") as g:
        p=ui.Pointer(g)
        front(g,p)
        desktop.close_all(g,p)
        desktop.launch(g,p,"files",1)
        files.visit(g,p,downloads)
        require(A not in files.entries(g),"preinstalled")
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
        require(A not in files.entries(g),"review installed a product")
        require((12003 in row["buttons"])==valid,"admission")
        if not valid:
            require("M8_JOB_FAILED" in log,"unexpected review result")
            return
        require("M8_JOB_DONE" in log and "MSI first-sequence properties applied: 3 skipped: 1" in row["output"],"first sequence")
        require("Selected original files: "+("106 " if phase=="include" else "105 ") in row["output"],"selection")
        row["install_output"]=task(g,p,12003,timeout=900)
        row["install_log"]=trace(g,phase+"-installed")
        save(phase,row)
    with boot("cold") as g:
        entries=files.entries(g)
        row["cold"]=trace(g,phase+"-cold")
        row["help_present"]=help_path in entries
        require(A+"/product.bin" in entries and A+"/7z.exe" in entries,"missing product")
        require(row["help_present"]==(phase=="include"),"wrong file on disk")
    require(ui.s.s.document(disk,target,len(data))==data,"input changed after boot")
    if phase=="exclude":
        try:ui.s.s.document(disk,help_path,1024*1024)
        except AssertionError as ex:
            if str(ex)!="Expected persistent file not found: "+help_path:raise
            row["raw_absence"]=str(ex)
        else:raise AssertionError("excluded help persisted")
    for filename in ("7z.exe","7-zip.chm"):
        if filename=="7-zip.chm" and phase=="exclude":continue
        row[filename]=digest(ui.s.s.document(disk,A+"/"+filename,1024*1024))
    save(phase,row)


if phase=="setup":
    work=ui.q.new_work("x09")
    disk=ui.q.sparse_disk(work/"owned.img",2*1024**3)
    report=dict(media)
    install(work,disk,out,report)
    save("results",report)
    (out/"work").write_text(str(work))
else:
    require(json.loads((out/"results.json").read_bytes())["media"]==media["media"],"wrong media")
    template=Path((out/"work").read_text())/"owned.img"
    work,disk,identity=copy_sparse(template,"x09-"+phase)
    exercise()
require(verify()==media,"media changed")
print(phase,"complete")
