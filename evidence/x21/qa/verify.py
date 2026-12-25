"""Independent X21 arithmetic and observation verifier. Python 3.12 standard library."""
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

def calc(index,x):
    mask=(1<<32)-1
    k=0x9e3779b9
    for i in range(1,30 if index==0 else 20):
        if index==0:
            x=(1664525*x+1013904223)^(k+i)
        else:
            x=((x*128)%2**32+x//2**25)+(k^i)
        x &= mask
    return x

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
    need(set(fixture["files"])=={"parent.exe","alpha.exe","beta.exe"},"payload")
    for file,h in fixture["files"].items():
        b=(w/"inputs"/name/(file+".bin")).read_bytes()
        pe=struct.unpack_from("<I",b,60)[0]
        machine,magic=(0x8664,0x20b) if file=="parent.exe" else (0x14c,0x10b)
        need(sha(b)==h and b[:2]==b"MZ" and b[pe:pe+4]==b"PE\0\0" and
             struct.unpack_from("<H",b,pe+4)[0]==machine and struct.unpack_from("<H",b,pe+24)[0]==magic,"machine")
        for disk in d["end"]["disk"],d["after"],d["final"]:
            need(disk["hashes"][path+file]["sha256"]==h,"installed file")
            need(disk["hashes"][path+".EngacerMSI/source.msi"]["sha256"]==sha(msi),"cached MSI")
            need(path+"product.bin" in disk["files"],"product")
    worker=d["worker"]
    need("PE source path: "+path+"parent.exe" in worker,"parent")
    lines=[line for line in worker.splitlines() if re.match("^[BCEXFZ] ",line)]
    need("".join(line[0] for line in lines) in {"BCXEBCXEZ","BXCEBXCEZ","BCXEBXCEZ","BXCEBCXEZ"},"records")
    for line in lines:
        need(re.fullmatch(r"[BCEXZ](?: [0-9a-f]{8}){"+str(9 if line[0]=="X" else 5)+"}",line),"format")
    rows={key:[[int(field,16) for field in line.split()[1:]] for line in lines if line[0]==key] for key in "BCEXZ"}
    parent=rows["B"][0][0]
    seed=fixture["seed"]
    count=seed&65535
    pids={parent}
    tids=set()
    exits=[]
    for i in range(2):
        arg=seed+i
        result=calc(i,arg)
        pid,teb,pid2,tid,sp,top,limit,x,actual=rows["X"][i]
        need(pid==pid2 and pid and tid and pid not in pids and tid not in tids,"identity")
        need(teb==0x5fe00000 and limit==0x5fef0000 and top==0x5ff00000 and limit<=sp<top,"TEB/stack")
        need((arg,result)==(x,actual),"calculation")
        need(rows["B"][i]==[parent,count,arg,0,0],"begin")
        need(rows["C"][i]==[parent,count,pid,tid,arg],"created")
        count+=3070
        need(rows["E"][i]==[parent,count,pid,tid,result],"exit status")
        pids.add(pid)
        tids.add(tid)
        exits.append((pid,result))
    need(rows["Z"]==[[parent,count,0,0,0]],"parent completion")
    ids=[int(p,16) for p in re.findall(r"M142_CHILD_CREATED command=0x0*3 pid=(0x[0-9a-f]+)",guest)]
    need(ids==[p for p,r in exits],"serial creates")
    observed=[(int(p,16),int(r,16)) for p,r in re.findall(r"M142_CHILD_EXIT pid=(0x[0-9a-f]+) code=(0x[0-9a-f]+)",guest)]
    need(observed==exits,"serial exits")
    need(f"M142_ROOT_EXIT pid=0x{parent:016x} code=0x0000000000000000" in guest and
         "M8_JOB_DONE code=0x0000000000000000" in guest,"parent exit")
    return exits
def main():
    healthy(text("base/install.log"))
    need("M6_INSTALL_PASS" in text("base/install.log"),"base install")
    need(base["iso"]==pin["iso"] and base["build"]==pin["build"],"base media")
    need(not any(x.lower().endswith(".msi") or x.lower().startswith("/applications/windows/") for x in base["files"]),"clean base")
    need(fixtures["a"]["seed"]!=fixtures["b"]["seed"] and fixtures["a"]["product"]!=fixtures["b"]["product"],"fresh input")
    for child in ("alpha.exe","beta.exe"):
        need(fixtures["a"]["files"][child]==fixtures["b"]["files"][child],"repeat input")
    need(fixtures["a"]["files"]["alpha.exe"]!=fixtures["a"]["files"]["beta.exe"],"distinct children")
    n=0
    for name in ("a","b"):
        d=read(name+"/observation.json")
        install=text(name+"/install.log")
        guest=text(name+"/guest.log")
        print(name,fixtures[name]["seed"],verify(name,d,install,guest))
        def changed(label,row=d,trace=guest):
            try:verify(name,row,install,trace)
            except ValueError as exc:
                need(str(exc)==label,"wrong rejection "+str(exc))
                return 1
            raise ValueError("missed "+label)
        n+=changed("media",dict(d,iso="0"*64))
        n+=changed("serial exits",trace=guest.replace("M142_CHILD_EXIT","OTHER",1))
        n+=changed("parent exit",trace=guest.replace("M142_ROOT_EXIT","OTHER",1))
        n+=changed("health",trace=guest+"\nerror 1117\n")
        n+=changed("health",trace=guest+"\nquarantine\n")
        n+=changed("health",trace=guest+"\nstatus=0x0000045d\n")
        copyd=copy.deepcopy(d)
        copyd["final"]["hashes"]["/Applications/Windows/"+fixtures[name]["product"]+"/alpha.exe"]["sha256"]="0"*64
        n+=changed("installed file",copyd)
        for key,pos,label in [("X",1,"identity"),("X",2,"TEB/stack"),("X",5,"TEB/stack"),("X",9,"calculation"),("E",5,"exit status"),("Z",2,"parent completion")]:
            line=next(l for l in d["worker"].splitlines() if l.startswith(key+" "))
            fields=line.split()
            fields[pos]="00000000"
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
    required={"pin.json","fixtures.json","verify.py","base/installed.png","base/base.json","base/install.log","README.md","parent.c","child.c","run.py","base.py","fixtures.py","trial.py","media.py"}
    for name in ("a","b"):
        required.update(name+"/"+f for f in ("observation.json","guest.log","install.log","selected.png","result.png","downloads.png","review.png","end.png"))
        required.update("inputs/"+name+"/"+f for f in ("orbit.msi","parent.exe.bin","alpha.exe.bin","beta.exe.bin"))
    need(required<=files,"missing checksums")
    print("verified checksums",len(files))
