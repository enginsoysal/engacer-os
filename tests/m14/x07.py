"""X07. Real volume writes, guest file checks and interrupted replacement."""
from pathlib import Path
from tempfile import TemporaryDirectory
import hashlib
import zlib
import re
import json
import os
import secrets
import struct
import subprocess
import sys
import time

if not __debug__:
    raise RuntimeError("Enable VM assertions")
os.environ["ENGACER12_IMAGE"]="EngacerOS-M14LOCAL"
sys.path.insert(0,str(Path.cwd()/"tests/m14"))
from local_build import verify, require, digest, ROOT
from helper261204_baseline_qemu import A, StoppedDisk, library, front, choose_file, task, ui, files, desktop
from lumen_qemu import install, shot
from pe_fingerprint import fingerprint
from m1 import command, pinned_tools
import runpy

# Load the matching observer next to this driver, even for an older build checkout.
files.entries=runpy.run_path(str(Path(__file__).resolve().parents[1]/"m12/files_observe.py"))["entries"]

out=Path(os.environ["X07"]).resolve()
out.mkdir(parents=True,exist_ok=True)
desktop.c.OUT=out
media=verify()
BASE="C:\\Program Files\\7-Zip\\"
def save(name,data):
    (out/name).write_bytes((json.dumps(data,indent=2)+"\n").encode())


def stage(items):
    vol=StoppedDisk(disk,library())
    try:
        for path,data in items.items():
            vol.put(path,data)
    finally:
        vol.close()
    for path,data in items.items():
        require(ui.s.s.document(disk,path,len(data))==data,path)


def boot(name,sector=None):
    fault=None if not sector else dict(event="write_aio",iotype="write",errno=5,sector=sector,once=True)
    vm=ui.guest(work/(name+"-"+secrets.token_hex(4)),disk,media="installed",
                ready="M7_DESKTOP_READY",ram=512,extra=["-cpu","max,x2apic=off,rdrand=on"],fault=fault)
    if fault:
        vm.args=[a.replace("werror=report","werror=stop,bootindex=1") for a in vm.args]
        require(any("werror=stop" in a for a in vm.args),"fault configuration")
    ui.s.normal_boot(vm)
    require(not any(".iso" in a.lower() for a in vm.args),"unexpected media")
    return vm


def setup():
    report=dict(media)
    install(work,disk,out,report)
    with boot("fresh") as g:
        require("M7_DESKTOP_READY build="+media["build_id"] in g.log(),"build mismatch")
        require(A not in files.entries(g),"unexpected preinstallation")
    path="/Users/Owner/Downloads/7z2606-x64.msi"
    package=(ROOT/"third_party/7zip/7z2606-x64.msi").read_bytes()
    stage({path:package})
    report["package_sha256"]=digest(package)
    (out/"work").write_text(str(work))
    save("setup.json",report)


def product():
    with boot("product") as g:
        p=ui.Pointer(g)
        front(g,p)
        desktop.close_all(g,p)
        desktop.launch(g,p,"files",1)
        files.visit(g,p,"/Users/Owner/Downloads")
        at=len(g.log())
        files.double(g,p,files.item(g,p,"7z2606-x64.msi"))
        g.wait("M8_JOB_DONE",at,120)
        p.drain()
        shot(g,out,"confirmation")
        task(g,p,12003,timeout=600)
        require(A+"/product.bin" in files.entries(g),"missing product")
        shot(g,out,"product")



def compile_probe(seed):
    tools=pinned_tools()
    with TemporaryDirectory() as tmp:
        d=Path(tmp)
        imports="ExitProcess GetStdHandle GetLastError CreateFileW GetTempPathW GetFileSize ReadFile WriteFile CloseHandle"
        (d/"k.def").write_text("LIBRARY kernel32.dll\nEXPORTS\n"+imports.replace(" ","\n")+"\n")
        (d/"seed.h").write_text(f"#define SEED {seed}u\n")
        command([tools["lld-link"],"/lib","/machine:x64","/def:"+str(d/"k.def"),"/out:"+str(d/"k.lib")])
        command([tools["clang"],"--target=x86_64-pc-windows-msvc","-O2","-ffreestanding","-fno-builtin",
                 "-fno-stack-protector","-mno-stack-arg-probe","-I",d,"-c",
                 Path(__file__).with_name("x07_client.c"),"-o",d/"run.obj"])
        command([tools["lld-link"],"/nodefaultlib","/timestamp:0","/subsystem:console","/manifest:no",
                 "/entry:entry","/dynamicbase","/fixed:no","/out:"+str(d/"run.exe"),d/"run.obj",d/"k.lib"])
        return (d/"run.exe").read_bytes()


def expected(seed,i,size=32):
    key=seed.to_bytes(4,"little")
    ident=i.to_bytes(2,"little")
    first=bytes((key[k%4]+ident[k%2]+37*k)&255 for k in range(256))
    if size==32:return first[:32]
    return b"".join(bytes(255-((x+p)&255) for x in first)*16 for p in range(size//4096))


def provision():
    seed=secrets.randbits(32)
    binary=compile_probe(seed)
    vol=StoppedDisk(disk,library())
    try:
        vol.put(A+"/volume.exe",binary)
        vol.mkdir(A+"/bulk")
        for i in range(1000):
            vol.put(A+f"/bulk/batch{i:04}.dat",expected(seed,i))
            if i%100==99:print("fixtures",i+1,flush=True)
    finally:
        vol.close()
    marker=f"volume.exe bytes={struct.unpack_from('<I',binary,struct.unpack_from('<I',binary,60)[0]+80)[0]} source-fnv32={fingerprint(binary)}"
    save("seed.json",dict(seed=seed,marker=marker,client=digest(binary)))
    save("provision.json",inspect(seed,1000,32))


def inspect(seed,number,size):
    # Independent byte-level read. No calls to the filesystem implementation.
    with disk.open("rb") as f:
        f.seek(1024+4*128+32)
        start,last=struct.unpack("<QQ",f.read(16))
        require(start==2369536 and last<disk.stat().st_size//512,"partition")
        banks=[]
        for bank in range(2):
            f.seek(start*512+bank*106*4096)
            h=f.read(4096)
            table=f.read(1536*280)
            if (h[:8]==b"ENGINEV6" and struct.unpack_from("<IIQ",h,8)==(2,280,(last-start+1)//8)
                and struct.unpack_from("<II",h,32)==(1536,zlib.crc32(table))
                and struct.unpack_from("<I",h,4092)[0]==zlib.crc32(h[:4092])):
                banks.append((struct.unpack_from("<Q",h,24)[0],bank,table))
        require(banks,"no valid catalog")
        generation,bank,table=max(banks)
        batch={}
        high=224
        entries=files_count=0
        for slot in range(1536):
            path,first,n,crc,kind=struct.unpack_from("<256sQQII",table,slot*280)
            if not kind:continue
            entries+=1
            if kind!=1:continue
            files_count+=1
            high=max(high,first+(n+4095)//4096)
            path=path.split(b"\0")[0].decode()
            match=re.search(r"/batch(\d{4})\.dat$",path)
            if not match:continue
            i=int(match[1])
            require(i not in batch and i<number and n==(size if i==1031 else 32),"unexpected file "+path)
            f.seek(start*512+first*4096)
            data=f.read(n)
            require(data==expected(seed,i,n) and zlib.crc32(data)==crc,"bad bytes "+path)
            batch[i]=dict(slot=slot,first=first,path=path,size=n,sha256=digest(data))
        require(len(batch)==number,("file count",len(batch),number))
        return dict(generation=generation,bank=bank,valid_banks=len(banks),entries=entries,files=files_count,
                    high=high,start=start,batch=[batch[i] for i in range(number)])


def run(name):
    config=json.loads((out/"seed.json").read_bytes())
    seed=config["seed"]
    fault=name=="interrupt"
    sector=None
    if fault:
        before=inspect(seed,1032,32)
        sector=before["start"]+(before["high"]+128)*8
    row=dict(media,sector=sector,**config)
    with boot(name,sector) as g:
        try:
            require("M7_DESKTOP_READY build="+media["build_id"] in g.log(),"kernel")
            p=ui.Pointer(g)
            front(g,p)
            p.desktop(12208,True)
            p.desktop(12200,True)
            p.desktop(12301,True)
            choose_file(g,p,A+"/volume.exe")
            at=len(g.log())
            p.desktop(54011,True,settle=False)
            deadline=time.monotonic()+900
            while time.monotonic()<deadline:
                log=g.log()[at:]
                if "M8_JOB_DONE" in log or "M8_JOB_FAILED" in log:break
                if fault and g.qmp("query-status")["status"]=="io-error":break
                time.sleep(.2)
            else:raise TimeoutError(log[-800:])
            if not fault:p.drain()
            raw=ui.memory(g,ui.symbol("info8",installed=True)[0],496+16384)
            row["state"],_,row["code"]=struct.unpack_from("<III",raw)
            row["output"]=raw[496:].split(b"\0",1)[0].decode(errors="replace")
            row["vm"]=g.qmp("query-status")["status"]
            print(row["vm"],row["code"],row["output"][-550:],flush=True)
            require(config["marker"] in row["output"],"client fingerprint")
            require("verified 1032 files" in row["output"],"readback")
            if fault:
                require(row["vm"]=="io-error" and "replacing 32 bytes" in row["output"] and
                        "closed replacement" not in row["output"],"write was not interrupted")
                g.process.kill()
                g.process.wait(timeout=10)
            else:
                require(row["state"]==2 and row["code"]==0 and "M8_JOB_DONE" in log,"client failure")
                require(dict(create="created 32 files",retry="closed replacement",
                             cold="verified replacement")[name] in row["output"],"phase")
                shot(g,out,name)
        finally:
            row["log"]=[s for s in g.log().splitlines() if s.startswith(("M8_","M142_","M7_DESKTOP_READY","W8_"))]
            save(name+".json",row)
    require(verify()==media,"media changed")
    row["volume"]=inspect(seed,1032,32 if name in ("create","interrupt") else 4194304)
    require(row["volume"]["batch"][-1]["slot"]>=1024,"old slot")
    if fault:
        with disk.open("rb") as f:
            f.seek((sector-8)*512)
            block=f.read(4096)
            failed=f.read(4096)
        replacement=expected(seed,1031,4194304)
        offsets=[i for i in range(0,len(replacement)-4096,4096) if replacement[i:i+4096]==block]
        require(offsets and all(failed!=replacement[i+4096:i+8192] for i in offsets),"partial extent missing")
        row["last_written"]=block.hex()
        row["interrupted_block"]=failed.hex()
    save(name+".json",row)


phase=sys.argv[1]
if phase=="setup":
    work=ui.q.new_work("x07")
    disk=ui.q.sparse_disk(work/"owned.img",2*1024**3)
    setup()
else:
    work=Path((out/"work").read_text())
    disk=work/"owned.img"
    require(json.loads((out/"setup.json").read_bytes())["media"]==media["media"],"wrong media")
    if phase=="product":product()
    elif phase=="provision":provision()
    elif phase in ("create","interrupt","retry","cold"):run(phase)
    else:raise ValueError(phase)
