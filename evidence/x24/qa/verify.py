"""X24 offline functional oracle. Use Python 3.12 from an evidence copy."""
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

def verify(name,d,install,guest):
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
        if file=="worker.exe":read_pe(b,pe)
        for disk in d["end"]["disk"],d["after"],d["final"]:
            need(disk["hashes"][path+file]["sha256"]==h,"installed file")
            need(disk["hashes"][path+".EngacerMSI/source.msi"]["sha256"]==sha(msi),"cached MSI")
            need(path+"product.bin" in disk["files"],"product")

    need("M8_PROCESS_FAULT" not in install,"install fault")
    worker=d["worker"]
    need("PE source path: "+path+"parent.exe" in worker,"parent")
    lines=[line for line in worker.splitlines() if re.match("^[BCEFPWTJDQZ] ",line)]
    widths={"P":8,"W":8,"T":9,"J":8,"D":7}
    for l in lines:
        need(re.fullmatch(r"[BCEPWTDJZ](?: [0-9a-f]{8}){"+str(widths.get(l[0],5))+"}",l),"format")
    rows=[(l[0],[int(f,16) for f in l.split()[1:]]) for l in lines]
    need("".join(k for k,r in rows if k!="C")=="BPW"+"T"*23+"JTJDEZ","timeline")
    need("".join(k for k,r in rows if k in "BCEZ")=="BCEZ","parent records")
    obj=dict(rows)
    parent=obj["B"][0]
    seed=fixture["seed"]
    count=seed&65535
    child,main,fs,teb,x,slot,t0,t1=obj["P"]
    need(len({t0,t1,main})==3 and min(t0,t1,main)>0 and fs==main and teb and slot!=0xffffffff,"thread IDs")
    need(x==seed and child!=parent and obj["B"]==[parent,count,seed,0,0] and obj["C"]==[parent,count,child,main,seed],"creation")
    wait=obj["W"]
    need(wait[:7]==[258,258,258,259,259,seed,0],"timeout")
    need(75<=wait[7]<5000,"clock")
    values=[seed^0x3562a417,seed^0xb5c18d73]
    tebs=[None,None]
    tids=[t0,t1]
    for step,t in enumerate(r for k,r in rows if k=="T"):
        turn=step%2
        roundno=step//2
        need(t[:3]==[step,turn,roundno],"handoff order")
        need(t[3]==t[4]==tids[turn],"thread switch")
        if step<2:tebs[turn]=t[5]
        need(tebs[turn]==t[5] and t[5] and not t[5]%4096,"worker TEB")
        need(t[8]==t[5]-20 and (t[8]+4)%16==0,"entry stack")
        need(t[6]==values[turn] and t[6]!=values[1-turn],"retained TLS")
        values[turn]=((1664525*values[turn]+1013904223)^((turn+1)*73+roundno))%2**32
        need(t[7]==values[turn],"TLS computation")
    need(len(set(tebs+[teb]))==3,"distinct TEBs")
    need(len(set(values))==2,"distinct results")
    for i,j in enumerate(r for k,r in rows if k=="J"):
        need(j[:4]==[i,tids[i],0,values[i]],"join")
        need(j[4:]==[23+i,seed,main,teb],"remaining state")
    need(obj["D"]==[24,main,main,teb,0,slot,0],"child completion")
    need(obj["E"]==[parent,count+3070,child,main,0] and obj["Z"]==[parent,count+3070,0,0,0],"parent completed")
    def f(v):return f"0x{v:016x}"
    serial=[line for line in guest.splitlines() if line.startswith(("M142_","PE32_THREAD_EXIT","M8_JOB_"))]
    def event(line):
        need(serial and serial.pop(0)==line,"event "+line.split()[0])
    event("M142_CHILD_CREATED command="+f(3)+" pid="+f(child))
    for i in range(2):
        event("PE32_THREAD_EXIT tid="+f(tids[i])+" code="+f(values[i])+" live="+f(2-i))
    event("M142_CHILD_EXIT pid="+f(child)+" code="+f(0))
    event("M142_ROOT_EXIT pid="+f(parent)+" code="+f(0))
    event("M8_JOB_DONE code="+f(0))
    need(not serial,"unexpected event")
    return seed,wait[7],list(map(hex,values))

def read_pe(b,pe):
    def u32(i):return struct.unpack_from("<I",b,i)[0]
    opt=pe+24
    section=opt+struct.unpack_from("<H",b,pe+20)[0]
    positions=[section+i*40 for i in range(struct.unpack_from("<H",b,pe+6)[0])]
    ranges=[struct.unpack_from("<III",b,p+12) for p in positions]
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
    need(set("GetTickCount GetCurrentThreadId CreateThread ExitThread GetExitCodeThread WaitForSingleObject CreateEventW SetEvent ResetEvent CloseHandle TlsAlloc TlsSetValue TlsGetValue TlsFree".split())<=names,"imports")

def main():
    healthy(text("base/install.log"))
    need("M6_INSTALL_PASS" in text("base/install.log") and "M8_PROCESS_FAULT" not in text("base/install.log"),"base install")
    need(base["iso"]==pin["iso"] and base["build"]==pin["build"],"base media")
    need(not any(x.lower().endswith(".msi") or x.lower().startswith("/applications/windows/") for x in base["files"]),"clean base")
    need(abs(fixtures["a"]["seed"]-fixtures["b"]["seed"])>2 and fixtures["a"]["product"]!=fixtures["b"]["product"],"fresh input")
    need(fixtures["a"]["files"]["worker.exe"]==fixtures["b"]["files"]["worker.exe"],"worker identity")
    n=0
    for name in ("a","b"):
        d=read(name+"/observation.json")
        install=text(name+"/install.log")
        guest=text(name+"/guest.log")
        print(name,verify(name,d,install,guest))
        def changed(label,row=d,trace=guest):
            try:verify(name,row,install,trace)
            except ValueError as exc:
                need(str(exc)==label,"wrong rejection "+str(exc))
                return 1
            raise ValueError("missed "+label)
        n+=changed("media",dict(d,iso="0"*64))
        for event in ("M142_CHILD_EXIT","M142_ROOT_EXIT","PE32_THREAD_EXIT"):
            n+=changed("event "+event,trace=guest.replace(event,"OTHER",1))
        n+=changed("health",trace=guest+"\nerror 1117\n")
        n+=changed("health",trace=guest+"\nquarantine\n")
        n+=changed("health",trace=guest+"\nstatus=0x0000045d\n")
        copyd=copy.deepcopy(d)
        copyd["final"]["hashes"]["/Applications/Windows/"+fixtures[name]["product"]+"/worker.exe"]["sha256"]="0"*64
        n+=changed("installed file",copyd)
        line=next(l for l in d["worker"].splitlines() if l.startswith("W "))
        n+=changed("clock",dict(d,worker=d["worker"].replace(line,line[:-8]+"00000000",1)))
        n+=changed("event PE32_THREAD_EXIT",trace=guest.replace("live=0x0000000000000002","live=0x0000000000000001"))
        for key,i,col,label in [
            ("P",0,3,"thread IDs"),("W",0,1,"timeout"),("W",0,4,"timeout"),("W",0,6,"timeout"),
            ("T",0,1,"handoff order"),("T",11,4,"thread switch"),("T",21,5,"thread switch"),
            ("T",16,6,"worker TEB"),("T",16,9,"entry stack"),("T",5,7,"retained TLS"),("T",23,8,"TLS computation"),
            ("J",0,3,"join"),("J",1,4,"join"),("J",0,5,"remaining state"),("J",1,6,"remaining state"),
            ("D",0,1,"child completion"),("D",0,5,"child completion"),("D",0,7,"child completion"),("E",0,5,"parent completed"),("Z",0,2,"parent completed")]:
            line=[l for l in d["worker"].splitlines() if l.startswith(key+" ")][i]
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
        required.update(name+"/"+f for f in ("observation.json","guest.log","install.log","selected.png","result.png","downloads.png","review.png","end.png"))
        required.update("inputs/"+name+"/"+f for f in ("orbit.msi","parent.exe.bin","worker.exe.bin"))
    need(required<=files,"missing checksums")
    print("verified checksums",len(files))





