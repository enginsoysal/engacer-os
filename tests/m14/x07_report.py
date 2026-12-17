"""Replay X07 observations and reject changes to the evidence."""
import copy
import hashlib
import json
from pathlib import Path
import sys

root=Path(sys.argv[1])
def read(name):
    return json.loads((root/(name+".json")).read_bytes())

def check(ok,why):
    if not ok: raise ValueError(why)

phases=("create","interrupt","retry","cold")
source=read("results")
config=read("seed")
rows={key:read(key) for key in ("setup","provision",*phases)}
seed=config["seed"]
def payload(i):
    return bytes(((seed>>(8*(j%4)))+(i>>(8*(j%2)))+37*j)%256 for j in range(32))
old=[hashlib.sha256(payload(i)).hexdigest() for i in range(1032)]
def page(k):
    return bytes(255-((payload(1031)[j%32]+32*37*(j//32)+k)%256) for j in range(256))*16
replacement=hashlib.sha256(b"".join(page(k) for k in range(1024))).hexdigest()
check(len(set(old))==1032,"ambiguous data")
def validate(r):
    for key in ("setup",*phases):
        for field in ("media","build_id","commit"):
            check(r[key][field]==source[field],"wrong build")
    install=r["setup"]["install"]
    check("ENGINE_OS_KERNEL_ENTRY build="+source["build_id"] in install and
          install[-1]=="M6_INSTALL_PASS","install")
    prior=None
    for key in ("provision",*phases):
        if key=="provision":
            vol=r[key]
            count=1000
        else:
            row=r[key]
            vol=row["volume"]
            count=1032
            check(all(row[k]==v for k,v in config.items()),"identity")
            text=row["output"]
            check(config["marker"] in text and "verified 1032 files" in text,"client")
            check(any("M7_DESKTOP_READY build="+source["build_id"] in s for s in row["log"]),"boot")
            log=row["log"]
            check(any(s.startswith("M8_CPL3_CREATED ") for s in log) and
                  not any("M8_JOB_FAILED" in s for s in log),"process trace")
            if key=="interrupt":
                check(row["state"]==1 and not any("M142_ROOT_EXIT" in s for s in log),"process ended")
                check(vol==prior,"catalog changed during interrupted data write")
                check(row["vm"]=="io-error" and "replacing 32 bytes" in text and
                      "closed replacement" not in text and not any("M8_JOB_DONE" in s for s in row["log"]),"interruption")
                check(row["sector"]==prior["start"]+(prior["high"]+128)*8,"fault sector")
                block=bytes.fromhex(row["last_written"])
                missing=bytes.fromhex(row["interrupted_block"])
                # This run targets a previously unused block on a fresh sparse disk.
                check(missing==bytes(4096),"unexpected failed block")
                start=r["retry"]["volume"]["batch"][-1]["first"]
                k=(row["sector"]-prior["start"])//8-start
                check(0<k<1024 and len(missing)==4096 and block==page(k-1) and missing!=page(k),"partial extent")
            else:
                check(row["vm"]=="running" and row["state"]==2 and row["code"]==0 and
                      log[-1]=="M8_JOB_DONE code=0x0000000000000000" and
                      any(s.startswith("M142_ROOT_EXIT ") and s.endswith(" code=0x0000000000000000") for s in log),"exit")
                check(dict(create="created 32 files",retry="closed replacement",cold="verified replacement")[key] in text,"operation")
        batch=vol["batch"]
        check(len(batch)==count and count<=vol["files"]<=vol["entries"]<=1536,"count")
        check(vol["valid_banks"] in (1,2),"catalog")
        for field in ("first","slot","path"):
            check(len(set(f[field] for f in batch))==count,"duplicate")
        for i,f in enumerate(batch):
            large=key in ("retry","cold") and i==1031
            check(f["path"].endswith(f"/batch{i:04}.dat") and 0<=f["slot"]<1536 and f["first"]>=224,"location")
            check(f["size"]==(4194304 if large else 32) and f["sha256"]==(replacement if large else old[i]),"bytes")
        end=224
        for f in sorted(batch,key=lambda entry:entry["first"]):
            check(f["first"]>=end,"overlapping extents")
            end=f["first"]+(f["size"]+4095)//4096
        check(end<=vol["high"],"extent beyond volume high water mark")
        if prior:
            if key=="create":check(vol["generation"]>prior["generation"],"no create commit")
            check(batch[-1]["slot"]>=1024 and vol["generation"]>=prior["generation"],"generation or slot")
            check(batch[:1000]==prior["batch"][:1000],"fixture changed")
            if key in ("interrupt","cold"):check(batch==prior["batch"],"lost files")
            if key=="retry":check(batch[:-1]==prior["batch"][:-1] and vol["generation"]>prior["generation"],"retry")
        prior=vol

validate(rows)
rejected={}
def reject(name,fn):
    r=copy.deepcopy(rows)
    fn(r)
    try:validate(r)
    except ValueError as ex:rejected[name]=str(ex)
    else:raise RuntimeError("accepted "+name)

reject("different ISO",lambda r:r["setup"].update(media={}))
reject("no install",lambda r:r["setup"].update(install=[]))
reject("missing fixture",lambda r:r["provision"]["batch"].pop())
reject("duplicate entry",lambda r:r["create"]["volume"]["batch"][-1].update(slot=r["create"]["volume"]["batch"][0]["slot"]))
reject("corrupt original",lambda r:r["interrupt"]["volume"]["batch"][-1].update(sha256=replacement))
reject("no pause",lambda r:r["interrupt"].update(vm="running"))
reject("already closed",lambda r:r["interrupt"].update(output=r["interrupt"]["output"]+"closed replacement"))
reject("no partial write",lambda r:r["interrupt"].update(last_written="00"*4096))
reject("failed client",lambda r:r["retry"].update(code=1))
reject("stale after retry",lambda r:r["retry"]["volume"]["batch"][-1].update(sha256=old[-1]))
reject("cold loss",lambda r:r["cold"]["volume"]["batch"].pop())
reject("no guest readback",lambda r:r["cold"].update(output=""))
reject("stale generation on create",lambda r:r["create"]["volume"].update(generation=r["provision"]["generation"]))
reject("changed catalog during interruption",lambda r:r["interrupt"]["volume"].update(generation=r["create"]["volume"]["generation"]+1))
reject("false completed process",lambda r:r["interrupt"].update(state=2))
reject("wrong failed block",lambda r:r["interrupt"].update(interrupted_block="ab"*4096))
reject("wrong installation build",lambda r:r["setup"].update(install=["M6_INSTALL_PASS"]))
reject("contradictory serial exit",lambda r:r["cold"]["log"].append("M8_JOB_FAILED"))
reject("extent past high water mark",lambda r:r["cold"]["volume"].update(high=225))
reject("wrong bank after failure",lambda r:r["interrupt"]["volume"].update(bank=1-r["create"]["volume"]["bank"]))
print(json.dumps(dict(commit=source["commit"],iso=source["media"]["EngacerOS-M14LOCAL.iso"],
                      replacement_sha256=replacement,rejected_evidence_mutations=rejected),indent=2))
