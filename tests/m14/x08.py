"""X08. Run from the clean build checkout with an external driver and stopped X06 disk."""
from pathlib import Path
import hashlib
import json
import os
import struct
import sys
import time
import zlib

if not __debug__:
    raise RuntimeError("Enable assertions")
os.environ["ENGACER12_IMAGE"]="EngacerOS-M14LOCAL"
sys.path[:0]=[str(Path.cwd()/"tests/m14"),str(Path(__file__).resolve().parents[2]/"tools/migration")]
from local_build import verify, require, digest
from lumen_qemu import install, shot, ui, desktop
from stage_volume import migrate

out=Path(os.environ["X08"]).resolve()
out.mkdir(parents=True,exist_ok=True)
desktop.c.OUT=out
src=Path(os.environ["LEGACY"]).resolve()
media=verify()
base=2369536*512
page=4096


def save(name,data):
    (out/(name+".json")).write_bytes((json.dumps(data,indent=2)+"\n").encode())


def whole(path):
    with path.open("rb") as f:
        return hashlib.file_digest(f,"sha256").hexdigest()


def read(path,pos,n):
    with path.open("rb") as f:
        f.seek(pos)
        b=f.read(n)
        require(len(b)==n,"short read")
        return b


def scan(path,version):
    """Raw evidence, independent of both the staging helper and the kernel."""
    slots,span=(1024,71) if version==1 else (1536,106)
    banks=[]
    for bank in range(2):
        at=base+bank*span*page
        h=read(path,at,page)
        t=read(path,at+page,slots*280)
        if (h[:8]==b"ENGINEV6" and struct.unpack_from("<II",h,8)==(version,280)
            and struct.unpack_from("<II",h,32)==(slots,zlib.crc32(t))
            and zlib.crc32(h[:4092])==int.from_bytes(h[4092:],"little")):
            banks.append((int.from_bytes(h[24:32],"little"),bank,t))
    require(banks,"no catalog")
    generation,bank,table=max(banks)
    rows={}
    with path.open("rb") as f:
        for i in range(slots):
            p,first,n,crc,kind=struct.unpack_from("<256sQQII",table,i*280)
            if not kind:continue
            key=p.split(b"\0")[0].decode()
            require(kind in (1,2) and key not in rows,"bad entry")
            f.seek(base+first*page)
            data=f.read(n)
            require(n==len(data) and zlib.crc32(data)==crc,"bad data "+key)
            rows[key]=dict(slot=i,first=first,size=n,kind=kind,sha256=digest(data),crc32=crc)
    return dict(generation=generation,bank=bank,banks=len(banks),entries=rows)


def guest(name,disk,ready,cut=None):
    fault=None if cut is None else dict(event="write_aio",iotype="write",errno=5,
                                       sector=base//512+cut*8,once=True)
    vm=ui.guest(work/name,disk,media="installed",ready=ready,ram=512,
                extra=["-cpu","max,x2apic=off,rdrand=on"],fault=fault)
    if fault:
        vm.args=[a.replace("werror=report","werror=stop") for a in vm.args]
        require(any("werror=stop" in a for a in vm.args),"fault not armed")
    ui.s.normal_boot(vm)
    require(not any(".iso" in a.lower() for a in vm.args),"unexpected ISO")
    return vm


def record(g,name):
    text=g.log()
    require("ENGINE_OS_KERNEL_ENTRY build="+media["build_id"] in text,"build")
    (out/(name+".txt")).write_bytes(("\n".join(s.rstrip() for s in text.splitlines())+"\n").encode())
    return [s for s in text.splitlines() if s.startswith(("M6_VOLUME","M6_INSTALLED","M7_DESKTOP_READY"))]


def setup():
    report=dict(media)
    install(work,template,out,report)
    report["source_sha256"]=whole(src)
    report["template_sha256"]=whole(template)
    scan(template,2)
    original=scan(src,1)
    require(original["banks"]==2,"source redundancy")
    save("before",original)
    save("results",report)
    (out/"work").write_text(str(work))


def stage(name):
    disk=work/(name+".img")
    gen,count=migrate(src,template,disk)
    require(gen==before["generation"] and count==sum(f["kind"]==1 for f in before["entries"].values()),"source")
    require(read(disk,base,8)==b"ENGIMP01" and not any(read(disk,base+106*page,106*page)),"not staged")
    return disk


def negative():
    disk=stage("bad")
    try:migrate(src,template,disk)
    except FileExistsError:pass
    else:raise AssertionError("existing file accepted")
    f=next(f for f in before["entries"].values() if f["size"]>0)
    pos=base+(f["first"]+64)*page
    with disk.open("r+b") as d:
        d.seek(pos)
        val=d.read(1)[0]
        d.seek(pos)
        d.write(bytes([val^1]))
    with guest("refused",disk,"M6_VOLUME_IMPORT_REFUSED") as g:
        log=record(g,"refused")
        require(log==["M6_VOLUME_IMPORT_CHECK","M6_VOLUME_IMPORT_REFUSED"],log)
    require(not any(read(disk,base+106*page,106*page)),"unexpected writes")
    save("negative",dict(position=pos,old=val,new=val^1,log=log))


def interrupt():
    disk=stage("candidate")
    header=read(disk,base,71*page)
    cut=115
    with guest("cut",disk,"M6_VOLUME_IMPORT_CHECK",cut) as g:
        deadline=time.monotonic()+120
        while (state:=g.qmp("query-status")["status"])!="io-error":
            require(time.monotonic()<deadline and "M6_VOLUME_IMPORT_COMMITTED" not in g.log(),"missing fault")
            time.sleep(.15)
        log=record(g,"cut")
        require(log==["M6_VOLUME_IMPORT_CHECK"],log)
        g.process.kill()
        g.process.wait(timeout=10)
    partial=read(disk,base+107*page,(cut-107)*page)
    require(any(partial) and not any(read(disk,base+cut*page,page)) and
            not any(read(disk,base+106*page,page)) and read(disk,base,71*page)==header,"invalid stop")
    (out/"partial.bin").write_bytes(partial)
    save("interrupt",dict(log=log,status=state,sector=base//512+cut*8,
         staged_sha256=digest(header),partial_sha256=digest(partial)))


def recover(name):
    disk=work/"candidate.img"
    with guest(name,disk,"M7_DESKTOP_READY") as g:
        log=record(g,name)
        expected=["M6_VOLUME_IMPORT_CHECK","M6_VOLUME_IMPORT_COMMITTED"] if name=="recovery" else []
        require(log==expected+["M6_INSTALLED_VOLUME","M7_DESKTOP_READY build="+media["build_id"]],log)
        shot(g,out,name)
    after=scan(disk,2)
    require(after["banks"]==2 and after["generation"]>=before["generation"]+2,"commit")
    for path,entry in before["entries"].items():
        require(after["entries"].get(path)==dict(entry,first=entry["first"]+64 if entry["size"] else 0),path)
    require((out/"partial.bin").read_bytes()==read(disk,base+107*page,8*page),"partial table mismatch")
    save(name,dict(after,log=log,table_prefix=digest(read(disk,base+107*page,8*page)),source_sha256=whole(src),template_sha256=whole(template)))


phase=sys.argv[1]
if phase=="setup":
    work=ui.q.new_work("x08")
    template=ui.q.sparse_disk(work/"owned.img",src.stat().st_size)
    setup()
else:
    work=Path((out/"work").read_text())
    template=work/"owned.img"
    before=json.loads((out/"before.json").read_bytes())
    report=json.loads((out/"results.json").read_bytes())
    require(report["media"]==media["media"] and whole(src)==report["source_sha256"]
            and whole(template)==report["template_sha256"],"inputs changed")
    if phase=="negative":negative()
    elif phase=="interrupt":interrupt()
    elif phase in ("recovery","cold"):recover(phase)
    else:raise ValueError(phase)
require(media==verify(),"changed ISO")
print(phase,"complete")
