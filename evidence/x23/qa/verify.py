"""X23 offline functional oracle. Use Python 3.12 from an evidence copy."""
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
    need(not re.search(r"KERNEL_PANIC|QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE|\b1117\b|M8_JOB_FAILED",log,re.I),"health")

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
        if file=="worker.exe":site,executable=read_pe(b,pe)
        for disk in d["end"]["disk"],d["after"],d["final"]:
            need(disk["hashes"][path+file]["sha256"]==h,"installed file")
            need(disk["hashes"][path+".EngacerMSI/source.msi"]["sha256"]==sha(msi),"cached MSI")
            need(path+"product.bin" in disk["files"],"product")

    need("M8_PROCESS_FAULT" not in install,"install fault")
    worker=d["worker"]
    need("PE source path: "+path+"parent.exe" in worker,"parent")
    lines=[line for line in worker.splitlines() if re.match("^[BCEFPHRZ] ",line)]
    widths={"P":5,"H":22,"R":13}
    for l in lines:
        need(re.fullmatch(r"[BCEPHRZ](?: [0-9a-f]{8}){"+str(widths.get(l[0],5))+"}",l),"format")
    rows=[(l[0],[int(f,16) for f in l.split()[1:]]) for l in lines]
    need("".join(k for k,r in rows if k!="C")=="BPHREBPEBPHREZ","records")
    need("".join(k for k,r in rows if k in "BCEZ")=="BCEBCEBCEZ","parent records")
    pid=rows[0][1][0]
    seed=fixture["seed"]
    need(pid>0 and seed%2==0,"seed")
    count=seed&65535
    children=set()
    tids=set()
    results=[]
    def f(v):return f"0x{v:016x}"
    serial=[line for line in guest.splitlines() if line.startswith(("M142_","M8_PROCESS_FAULT","PE32_FILTER","PE32_RESUME","M8_JOB_"))]
    def event(prefix):
        line=serial.pop(0) if serial else ""
        if prefix.endswith("address="):
            valid=re.fullmatch(re.escape(prefix)+r"0x[0-9a-f]{16}",line)
        else:
            valid=line==prefix
        need(valid,"event "+prefix.split()[0])
    for i in range(3):
        arg=seed+i
        start=next(k for k,row in enumerate(rows) if row[0]=="B")
        end=next(k for k,row in enumerate(rows) if row[0]=="E")
        batch,rows=rows[start:end+1],rows[end+1:]
        values=dict(batch)
        cp,_,child,tid,_=values["C"]
        need(child and child!=pid and child not in children and tid and tid not in tids,"identity")
        children.add(child)
        tids.add(tid)
        need(values["B"]==[pid,count,arg,0,0] and values["C"]==[pid,count,child,tid,arg],"creation")
        p=values["P"]
        need(p[:4]==[child,arg,site,site+2],"image address")
        event("M142_CHILD_CREATED command="+f(3)+" pid="+f(child))
        event("M8_PROCESS_FAULT vector="+f(0)+" rip="+f(site)+" address=")
        exitcode=0xc0000094
        if i==1:
            need(p[4]==0 and "R" not in values and "H" not in values,"unhandled")
        else:
            need(any(a<=p[4]<b for a,b in executable),"handler address")
            event("PE32_FILTER pid="+f(child)+" code="+f(0xc0000094)+" eip="+f(site)+" handler="+f(p[4]))
            h=values["H"]
            r=values["R"]
            need(h[:6]==[1,0xc0000094,0,site,0,0x10007],"exception record")
            need(h[6:10]==[0,0x43,0x23,0x23] and h[18]==0x3b and h[21]==0x23,"segments")
            need(h[17]==site,"EIP")
            sp=h[20]
            need(0x5fef0000<=sp<0x5ff00000 and sp%4==0 and r[1]==sp==r[11],"ESP")
            need(h[19]&0x8d5==r[3]&0x8d5 and r[3]&1,"flags")
            ebx,edx,esi,edi,ebp=0x1234abcd,0x13572468,0x7d8f4931,0x23944115,0x3da909c5
            need(h[10:17]==[edi,esi,ebx,edx,0,arg,ebp],"original registers")
            event("PE32_RESUME pid="+f(child)+" eip="+f(site+2)+" esp="+f(sp))
            exitcode=(arg*263+931+0x56781234+1)&0xffffffff
            need(r[0]==arg and r[2]==r[12]==0x43,"observed FS")
            need(r[4:11]==[exitcode,ebx,0,edx,esi,edi,ebp],"resumed registers")
        count+=3070
        need(values["E"]==[pid,count,child,tid,exitcode],"child status")
        event("M142_CHILD_EXIT pid="+f(child)+" code="+f(exitcode))
        results.append(hex(exitcode))
    need(rows==[("Z",[pid,count,0,0,0])],"parent completed")
    event("M142_ROOT_EXIT pid="+f(pid)+" code="+f(0))
    event("M8_JOB_DONE code="+f(0))
    need(not serial,"unexpected event")
    return seed,hex(site),results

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
    need({"SetUnhandledExceptionFilter","WriteFile","ExitProcess","GetCommandLineW"}<=names,"imports")
    sites=[]
    executable=[]
    for p,(rva,size,raw) in zip(positions,ranges):
        if not (u32(p+36)&0x20000000): continue
        base=0x41000000+rva
        executable.append((base,base+size))
        # DIV ECX followed immediately by ADC EAX,0x56781234.
        sites.extend(base+m.start() for m in re.finditer(bytes.fromhex("f7 f1 15 34 12 78 56"),b[raw:raw+size]))
    need(len(sites)==1,"unique divide site")
    return sites[0],executable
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
        for event in ("M142_CHILD_EXIT","M142_ROOT_EXIT","PE32_FILTER","PE32_RESUME","M8_PROCESS_FAULT"):
            n+=changed("event "+event,trace=guest.replace(event,"OTHER",1))
        n+=changed("health",trace=guest+"\nerror 1117\n")
        n+=changed("health",trace=guest+"\nquarantine\n")
        n+=changed("health",trace=guest+"\nstatus=0x0000045d\n")
        copyd=copy.deepcopy(d)
        copyd["final"]["hashes"]["/Applications/Windows/"+fixtures[name]["product"]+"/worker.exe"]["sha256"]="0"*64
        n+=changed("installed file",copyd)
        for key,i,col,label in [
            ("P",0,3,"image address"),("P",1,5,"unhandled"),("H",0,2,"exception record"),
            ("H",0,4,"exception record"),("H",0,8,"segments"),("H",0,16,"original registers"),
            ("H",0,18,"EIP"),("H",0,20,"flags"),("H",0,21,"ESP"),
            ("R",0,3,"observed FS"),("R",1,5,"resumed registers"),("R",0,7,"resumed registers"),
            ("E",1,5,"child status"),("E",2,5,"child status"),("Z",0,2,"parent completed")]:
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

