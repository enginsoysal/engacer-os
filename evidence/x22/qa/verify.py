"""X22 offline functional oracle. Use Python 3.12 from an evidence copy."""
from pathlib import Path
import copy, hashlib, json, re, struct

w=Path(__file__).resolve().parent
def read(n):return json.loads((w/n).read_bytes())
def text(n):return (w/n).read_text(encoding="utf8")
def sha(data):return hashlib.sha256(data).hexdigest()
def need(cond,msg):
    if not cond: raise ValueError(msg)
pin=read("pin.json")
fixtures=read("fixtures.json")
base=read("base/base.json")

def healthy(log):
    need("ENGINE_OS_KERNEL_ENTRY build="+pin["build"] in log,"boot")
    need(not re.search(r"KERNEL_PANIC|QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE|\b1117\b|M8_PROCESS_FAULT|M8_JOB_FAILED",log,re.I),"health")

def fnv(b):
    h=2166136261
    for v in b:h=((h^v)*16777619)&0xffffffff
    return h

def verify(name,d,install,guest,raw):
    fixture=fixtures[name]
    path="/Applications/Windows/"+fixture["product"]+"/"
    msi=(w/"inputs"/name/"orbit.msi").read_bytes()
    need(d["iso"]==pin["iso"] and d["build"]==pin["build"],"media")
    need(d["proof"]["source_sha256"]==d["proof"]["clone_sha256"]==base["disk"],"clone")
    need(d["sha256"]==sha(msi)==fixture["sha256"] and d["bytes"]==len(msi),"MSI")
    need(d["before"]["hashes"][d["target"]]["sha256"]==sha(msi),"staged")
    need(not any(x.startswith(path) for x in d["before"]["files"]+d["review"]["disk"]["files"]),"prior installation")
    need(12003 in d["review"]["buttons"],"review")
    for log in install,guest:
        healthy(log)
        need("M7_DESKTOP_READY build="+pin["build"] in log,"desktop")
    need(len(re.findall(r"M8_JOB_DONE code=0x0+\b",install))==2,"install jobs")
    need(set(fixture["files"])=={"parent.exe","worker.exe"},"payload")
    for file,h in fixture["files"].items():
        b=(w/"inputs"/name/(file+".bin")).read_bytes()
        pe=struct.unpack_from("<I",b,60)[0]
        machine,magic=(0x8664,0x20b) if file=="parent.exe" else (0x14c,0x10b)
        need(sha(b)==h and b[:2]==b"MZ" and b[pe:pe+4]==b"PE\0\0" and
             struct.unpack_from("<H",b,pe+4)[0]==machine and struct.unpack_from("<H",b,pe+24)[0]==magic,"machine")
        if file=="worker.exe":check_imports(b,pe)
        for disk in d["end"]["disk"],d["after"],d["final"]:
            need(disk["hashes"][path+file]["sha256"]==h,"installed file")
            need(disk["hashes"][path+".EngacerMSI/source.msi"]["sha256"]==sha(msi),"cached MSI")
            need(path+"product.bin" in disk["files"],"product")
    docs="/Users/Owner/Documents/"
    for file in ("input.bin","guard.bin"):
        initial=(w/"inputs"/name/file).read_bytes()
        need(sha(initial)==fixture["data"][file],"fixture")
        need(raw[file]==initial,"unchanged "+file)
        for disk in d["before"],d["after"],d["final"]:
            need(disk["hashes"][docs+file]=={"sha256":sha(initial),"size":len(initial)},"disk "+file)
    need(all(docs+"output.bin" not in snapshot["files"] for snapshot in (d["before"],d["after"])),"preexisting output")
    n=fixture["seed"]
    need(len(raw["input.bin"])==n and n>=8193,"size")
    expect=bytes(x^((139*i+37)%256) for i,x in enumerate(reversed(raw["input.bin"])))
    need(raw["output.bin"]==expect,"output")
    need(d["final"]["hashes"][docs+"output.bin"]=={"size":n,"sha256":sha(expect)},"output digest")
    checksum=fnv(expect)
    worker=d["worker"]
    need("PE source path: "+path+"parent.exe" in worker,"parent")
    lines=[line for line in worker.splitlines() if re.match("^[BCEIFZ] ",line)]
    need("".join(l[0] for l in lines if l[0]!="I")=="BCEZ" and lines[0][0]=="B" and lines[-2][0]=="E","parent records")
    for line in lines:
        need(re.fullmatch(r"[BCEIZ](?: [0-9a-f]{8}){"+str(7 if line[0]=="I" else 5)+"}",line),"format")
    rows={key:[[int(field,16) for field in line.split()[1:]] for line in lines if line[0]==key] for key in "BCEIZ"}
    parent=rows["B"][0][0]
    pid,tid=rows["C"][0][2:4]
    need(pid!=parent and pid and tid,"identity")
    need(rows["B"]==[[parent,n,n,0,0]] and rows["C"]==[[parent,n,pid,tid,n]],"creation")
    need(rows["E"]==[[parent,n+3070,pid,tid,checksum]],"exit status")
    need(rows["Z"]==[[parent,n+3070,0,0,0]],"parent completion")
    need([r[1] for r in rows["I"]]==list(range(1,21)),"sequence")
    sentinel=fnv(bytes((19*i+13)%256 for i in range(8192)))
    for child,i,pre,post,ret,error,count in rows["I"]:
        need(child==pid and pre==post and 0x5fef0000<=pre<0x5ff00000 and pre%4==0,"ESP")
        if i in (3,4,7,8):need((ret,error,count)==(0,998,0),"buffer rejection")
        elif i==20:need((ret,error)==(0,487),"repeat release")
        elif i in (1,10):need(ret and ret%65536==0 and ret+2*n<2**32,"allocation")
        elif i in (2,6,13,16):need(ret!=0xffffffff,"open")
        else:need(ret==1,"success")
        if i in (11,14,17):need(count==n,"length")
        if i==9:need(count==sentinel,"preserved memory")
        if i==19:need(count==checksum,"readback")
    need(f"M142_CHILD_CREATED command=0x0000000000000003 pid=0x{pid:016x}" in guest,"serial create")
    need(guest.count("M142_CHILD_EXIT")==1 and f"M142_CHILD_EXIT pid=0x{pid:016x} code=0x{checksum:016x}" in guest,"serial exit")
    need(f"M142_ROOT_EXIT pid=0x{parent:016x} code=0x0000000000000000" in guest and
         "M8_JOB_DONE code=0x0000000000000000" in guest,"parent exit")
    return n,sha(expect),hex(checksum)

def check_imports(b,pe):
    def u32(i):return struct.unpack_from("<I",b,i)[0]
    opt=pe+24
    section=opt+struct.unpack_from("<H",b,pe+20)[0]
    ranges=[struct.unpack_from("<III",b,section+i*40+12) for i in range(struct.unpack_from("<H",b,pe+6)[0])]
    def off(addr):
        for rva,size,raw in ranges:
            if rva<=addr<rva+size:return raw+addr-rva
        raise ValueError("unmapped import")
    imp=off(u32(opt+104))
    need(b[off(u32(imp+12)):].split(b"\0",1)[0].lower()==b"kernel32.dll","DLL")
    loc=off(u32(imp) or u32(imp+16))
    names=set()
    while u32(loc):
        names.add(b[off(u32(loc))+2:].split(b"\0",1)[0].decode("ascii"))
        loc+=4
    need({"CreateFileW","ReadFile","WriteFile","CloseHandle","VirtualAlloc","VirtualFree","GetLastError"}<=names,"imports")
def main():
    healthy(text("base/install.log"))
    need("M6_INSTALL_PASS" in text("base/install.log"),"base install")
    need(base["iso"]==pin["iso"] and base["build"]==pin["build"],"base media")
    need(not any(x.lower().endswith(".msi") or x.lower().startswith("/applications/windows/") for x in base["files"]),"clean base")
    need(fixtures["a"]["seed"]!=fixtures["b"]["seed"] and fixtures["a"]["product"]!=fixtures["b"]["product"],"fresh input")
    need(fixtures["a"]["files"]["worker.exe"]==fixtures["b"]["files"]["worker.exe"],"worker identity")
    need(fixtures["a"]["data"]["input.bin"]!=fixtures["b"]["data"]["input.bin"],"independent input")
    n=0
    for name in ("a","b"):
        d=read(name+"/observation.json")
        install=text(name+"/install.log")
        guest=text(name+"/guest.log")
        raw={f:(w/name/f).read_bytes() for f in ["input.bin","guard.bin","output.bin"]}
        print(name,verify(name,d,install,guest,raw))
        def changed(label,row=d,trace=guest,data=raw):
            try:verify(name,row,install,trace,data)
            except ValueError as exc:
                need(str(exc)==label,"wrong rejection "+str(exc))
                return 1
            raise ValueError("missed "+label)
        n+=changed("media",dict(d,iso="0"*64))
        n+=changed("serial exit",trace=guest.replace("M142_CHILD_EXIT","OTHER",1))
        n+=changed("parent exit",trace=guest.replace("M142_ROOT_EXIT","OTHER",1))
        n+=changed("health",trace=guest+"\nerror 1117\n")
        n+=changed("health",trace=guest+"\nquarantine\n")
        n+=changed("health",trace=guest+"\nstatus=0x0000045d\n")
        for file in raw:
            b=raw[file]
            n+=changed("output" if file=="output.bin" else "unchanged "+file,data={**raw,file:bytes([b[0]^1])+b[1:]})
        copyd=copy.deepcopy(d)
        copyd["final"]["hashes"]["/Applications/Windows/"+fixtures[name]["product"]+"/worker.exe"]["sha256"]="0"*64
        n+=changed("installed file",copyd)
        for i,col,label in [(1,3,"ESP"),(3,6,"buffer rejection"),(4,7,"buffer rejection"),(7,5,"buffer rejection"),(8,6,"buffer rejection"),(9,7,"preserved memory"),(10,5,"allocation"),(14,7,"length"),(17,7,"length"),(19,7,"readback"),(20,5,"repeat release")]:
            line=[l for l in d["worker"].splitlines() if l.startswith("I ")][i-1]
            fields=line.split()
            fields[col]=f"{int(fields[col],16)^1:08x}"
            n+=changed(label,dict(d,worker=d["worker"].replace(line," ".join(fields),1)))
    print("altered observations rejected",n)
    print("no 1117 or quarantine markers in the five retained serial logs")
if __name__=="__main__":
    main()
    files=set()
    for line in text("SHA256SUMS").splitlines():
        checksum,rel=line.split("  ",1)
        p=(w/rel).resolve()
        need(p.is_relative_to(w) and rel not in files and sha(p.read_bytes())==checksum,"checksum "+rel)
        files.add(rel)
    required={"pin.json","fixtures.json","verify.py","base/installed.png","base/base.json","base/install.log","README.md","parent.c","child.c","run.py","base.py","fixtures.py","trial.py","media.py","rebuild.py"}
    for name in ("a","b"):
        required.update(name+"/"+f for f in ("observation.json","guest.log","install.log","selected.png","result.png","downloads.png","review.png","end.png","input.bin","guard.bin","output.bin"))
        required.update("inputs/"+name+"/"+f for f in ("orbit.msi","parent.exe.bin","worker.exe.bin","input.bin","guard.bin"))
    need(required<=files,"missing checksums")
    print("verified checksums",len(files))
