"""X25 offline functional oracle. Use Python 3.12 from an evidence copy."""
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
    need(set(fixture["files"])=={"parent.exe","worker.exe","orbit.dll","wheel.dll","wide.dll","reject.dll"},"payload")
    modules={}
    for file,h in fixture["files"].items():
        b=(w/"inputs"/name/(file+".bin")).read_bytes()
        pe=struct.unpack_from("<I",b,60)[0]
        machine,magic=(0x8664,0x20b) if file in ("parent.exe","wide.dll") else (0x14c,0x10b)
        need(sha(b)==h and b[:2]==b"MZ" and b[pe:pe+4]==b"PE\0\0" and
             struct.unpack_from("<H",b,pe+4)[0]==machine and struct.unpack_from("<H",b,pe+24)[0]==magic,"machine")
        need(bool(b[pe+23]&32)==file.endswith(".dll"),"DLL bit")
        if machine==0x14c:modules[file]=read_pe(b,pe,file)
        for disk in d["end"]["disk"],d["after"],d["final"]:
            need(disk["hashes"][path+file]["sha256"]==h,"installed file")
            need(disk["hashes"][path+".EngacerMSI/source.msi"]["sha256"]==sha(msi),"cached MSI")
            need(path+"product.bin" in disk["files"],"product")

    need("M8_PROCESS_FAULT" not in install,"install fault")
    worker=d["worker"]
    need("PE source path: "+path+"parent.exe" in worker,"parent")

    lines=[line for line in worker.splitlines() if re.match("^[BCEFPQLANVKUGWRYZ] ",line)]
    widths={"P":2,"L":9,"A":9,"N":2,"V":2,"K":9,"U":9,"G":4,"W":2,"R":2,"Y":2}
    for l in lines:
        need(re.fullmatch(r"[BCEPLANVKUGWRYZ](?: [0-9a-f]{8}){"+str(widths.get(l[0],5))+"}",l),"format")
    rows=[(l[0],[int(f,16) for f in l.split()[1:]]) for l in lines]
    need("".join(k for k,r in rows if k!="C")=="BPLANVKUGWRRYLANVKUGEZ","timeline")
    need("".join(k for k,r in rows if k in "BCEZ")=="BCEZ","parent records")
    obj=dict(rows)
    parent=obj["B"][0]
    seed=fixture["seed"]
    count=seed&65535
    child,x=obj["P"]
    need(child and parent!=child and x==seed and obj["B"]==[parent,count,seed,0,0] and obj["C"][:3]==[parent,count,child] and obj["C"][3] and obj["C"][4]==seed,"creation")
    keep=[r for k,r in rows if k in "LANVKUG"]
    need(obj["W"]==[0,193],"wrong bitness")
    def f(v):return f"0x{v:016x}"
    serial=[line for line in guest.splitlines() if line.startswith(("M142_","PE32_DLL_MAP","PE32_DLL_UNMAP","M8_JOB_"))]
    def event(line):
        need(serial and serial.pop(0)==line,"event "+line.split()[0])
    event("M142_CHILD_CREATED command="+f(3)+" pid="+f(child))
    reports=[r for k,r in rows if k=="R"]
    failed=reports[0][1]
    need(failed and reports==[[1,failed],[0,failed]],"refused callbacks")
    need(obj["Y"]==[0,1114],"rejected initialization")
    result=[]
    for i in range(2):
        l,a,n,v,k,u,g=keep[i*7:i*7+7]
        if i:
            event("PE32_DLL_MAP path="+path+"reject.dll base="+f(failed))
            event("PE32_DLL_UNMAP base="+f(failed))
        x=seed+3571*i
        orbit,wheel=l[2],l[4]
        need(l[:2]==[i,x] and orbit and wheel and orbit!=wheel and l[3]==orbit,"duplicate reference")
        addresses={"orbit.dll":orbit,"wheel.dll":wheel}
        for name,addr in addresses.items():
            rva,preferred,size=modules[name]
            need(addr!=preferred and addr%4096==0 and addr+size<=2**32,"relocated image")
        need(orbit+modules["orbit.dll"][2]<=wheel or wheel+modules["wheel.dll"][2]<=orbit,"separate mapping")
        need(l[5:7]==[orbit+modules["orbit.dll"][0],wheel+modules["wheel.dll"][0]],"export address")
        need(a==[0,1,1,2,1,0,0,orbit,wheel],"initialization")
        need(n==[0,127],"missing symbol")
        one,two,three=oracle(x)
        need(l[7:]==[one,two] and v==[l[5],three],"calculation")
        need(k==[0,1,1,3,2,0,0,orbit,wheel],"retained reference")
        need(u==[2,1,1,3,2,1,2,orbit,wheel],"detach order")
        need(g==[0,126,0,126],"stale handles")
        result.append(one^two^three)
        maps=["PE32_DLL_MAP path="+path+name+" base="+f(addr) for name,addr in addresses.items()]
        need(sorted(serial[:2])==sorted(maps),"module paths")
        del serial[:2]
        for addr in [orbit,wheel]:
            event("PE32_DLL_UNMAP base="+f(addr))
    code=(result[0]*17+result[1])%2**32
    need(obj["E"]==[parent,count+3070,child,obj["C"][3],code] and obj["Z"]==[parent,count+3070,0,0,0],"parent completed")
    event("M142_CHILD_EXIT pid="+f(child)+" code="+f(code))
    event("M142_ROOT_EXIT pid="+f(parent)+" code="+f(0))
    event("M8_JOB_DONE code="+f(0))
    need(not serial,"unexpected event")
    return seed,hex(code)

def oracle(x):
    def mix(value,call):
        return ((value*2654435761+call)^0x173bedc5)%2**32
    return ((mix(x^0x536927c1,1)+113)%2**32,mix(x+1,2),(mix((x+2)^0x536927c1,3)+226)%2**32)

def read_pe(b,pe,file):
    def u32(i):return struct.unpack_from("<I",b,i)[0]
    opt=pe+24
    section=opt+struct.unpack_from("<H",b,pe+20)[0]
    positions=[section+i*40 for i in range(struct.unpack_from("<H",b,pe+6)[0])]
    ranges=[struct.unpack_from("<III",b,p+12) for p in positions]
    def off(addr):
        for rva,size,raw in ranges:
            if rva<=addr<rva+size:return raw+addr-rva
        raise ValueError("unmapped import")

    def string(addr):return b[off(addr):].split(b"\0",1)[0].decode("ascii")
    def imports(dll):
        imp=off(u32(opt+104))
        need(string(u32(imp+12)).lower()==dll,"import library")
        loc=off(u32(imp) or u32(imp+16))
        names=set()
        while u32(loc):
            names.add(string(u32(loc)+2))
            loc+=4
        return names
    if file=="worker.exe":
        need({"LoadLibraryW","GetProcAddress","FreeLibrary","GetLastError"}<=imports("kernel32.dll"),"worker imports")
        return
    if file=="reject.dll":need({"WriteFile","GetStdHandle"}<=imports("kernel32.dll"),"reject imports")
    if file=="orbit.dll":need(imports("wheel.dll")=={"Mix"},"dependency")
    rel=off(u32(opt+136))
    need(u32(opt+140)>=10 and any(struct.unpack_from("<H",b,i)[0]>>12==3 for i in range(rel+8,rel+u32(rel+4),2)),"HIGHLOW")
    exp=off(u32(opt+96))
    need(u32(exp+24)==1 and string(u32(off(u32(exp+32))))==("Fold" if file=="orbit.dll" else "Mix" if file=="wheel.dll" else "WrongWidth"),"export")
    index=struct.unpack_from("<H",b,off(u32(exp+36)))[0]
    rva=u32(off(u32(exp+28))+4*index)
    for addr in [u32(opt+16),rva]:
        need(any(start<=addr<start+size and u32(p+36)&0x20000000 for p,(start,size,raw) in zip(positions,ranges)),"executable address")
    return rva,u32(opt+28),u32(opt+56)

def main():
    healthy(text("base/install.log"))
    need("M6_INSTALL_PASS" in text("base/install.log") and "M8_PROCESS_FAULT" not in text("base/install.log"),"base install")
    need(base["iso"]==pin["iso"] and base["build"]==pin["build"],"base media")
    need(not any(x.lower().endswith(".msi") or x.lower().startswith("/applications/windows/") for x in base["files"]),"clean base")
    need(abs(fixtures["a"]["seed"]-fixtures["b"]["seed"])>2 and fixtures["a"]["product"]!=fixtures["b"]["product"],"fresh input")
    for filename in ["worker.exe","wheel.dll","orbit.dll","wide.dll","reject.dll"]:need(fixtures["a"]["files"][filename]==fixtures["b"]["files"][filename],"worker and DLL identity")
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
        for event in ("M142_CHILD_EXIT","M142_ROOT_EXIT","PE32_DLL_UNMAP"):
            n+=changed("event "+event,trace=guest.replace(event,"OTHER",1))
        n+=changed("health",trace=guest+"\nerror 1117\n")
        n+=changed("health",trace=guest+"\nquarantine\n")
        n+=changed("health",trace=guest+"\nstatus=0x0000045d\n")
        copyd=copy.deepcopy(d)
        copyd["final"]["hashes"]["/Applications/Windows/"+fixtures[name]["product"]+"/worker.exe"]["sha256"]="0"*64
        n+=changed("installed file",copyd)

        n+=changed("module paths",trace=guest.replace("PE32_DLL_MAP","OOPS",1))
        for key,i,col,label in [
            ("P",0,2,"creation"),("L",0,4,"duplicate reference"),("L",1,6,"export address"),
            ("L",0,8,"calculation"),("L",1,9,"calculation"),("A",1,2,"initialization"),
            ("A",0,3,"initialization"),("N",1,2,"missing symbol"),("V",1,2,"calculation"),
            ("K",0,1,"retained reference"),("K",1,4,"retained reference"),("U",0,6,"detach order"),
            ("U",1,7,"detach order"),("G",0,2,"stale handles"),("G",1,4,"stale handles"),
            ("W",0,2,"wrong bitness"),("R",1,1,"refused callbacks"),("Y",0,2,"rejected initialization"),("E",0,5,"parent completed"),("Z",0,2,"parent completed")]:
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
    required={"pin.json","fixtures.json","verify.py","base/installed.png","base/base.json","base/install.log","README.md","parent.c","child.c","library.c","run.py","base.py","fixtures.py","trial.py","media.py","rebuild.py"}
    for name in ("a","b"):
        required.update(name+"/"+f for f in ("observation.json","guest.log","install.log","selected.png","result.png","downloads.png","review.png","end.png"))
        required.update("inputs/"+name+"/"+f for f in ("orbit.msi","parent.exe.bin","worker.exe.bin","orbit.dll.bin","wheel.dll.bin","wide.dll.bin","reject.dll.bin"))
    need(required<=files,"missing checksums")
    print("verified checksums",len(files))







