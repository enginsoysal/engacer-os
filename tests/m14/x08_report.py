"""Verify X08 saved observations. No imports from the disk tool or VM driver."""
from pathlib import Path
import copy
import hashlib
import json
import struct
import sys

root=Path(sys.argv[1])
names=("results","before","negative","interrupt","recovery","cold")
rows={k:json.loads((root/(k+".json")).read_bytes()) for k in names}
partial=(root/"partial.bin").read_bytes()
sha=lambda b:hashlib.sha256(b).hexdigest()


def require(ok,reason):
    if not ok:raise ValueError(reason)


def validate(data):
    media,old,bad,stop,after,cold=[data[k] for k in names]
    build=media["build_id"]
    require("ENGINE_OS_KERNEL_ENTRY build="+build in media["install"] and
            media["install"][-1]=="M6_INSTALL_PASS","install")
    require(media["source_sha256"]!=media["template_sha256"],"inputs")
    require(old["banks"]==2 and old["entries"] and old["generation"]>0,"source")
    require(bad["new"]==bad["old"]^1 and
            bad["log"]==["M6_VOLUME_IMPORT_CHECK","M6_VOLUME_IMPORT_REFUSED"],"corruption")
    require(stop["status"]=="io-error" and stop["sector"]==2369536+115*8 and
            stop["log"]==["M6_VOLUME_IMPORT_CHECK"],"interruption")
    require(len(partial)==32768 and any(partial) and sha(partial)==stop["partial_sha256"],"partial")
    expected=bytearray(1536*280)
    seen=set()
    for path,f in old["entries"].items():
        require(0<=f["slot"]<1024 and f["slot"] not in seen and f["kind"] in (1,2),"old entry")
        seen.add(f["slot"])
        first=f["first"]+64 if f["size"] else 0
        struct.pack_into("<256sQQII",expected,f["slot"]*280,path.encode(),first,f["size"],f["crc32"],f["kind"])
        for row in (after,cold):
            require(row["entries"].get(path)==dict(f,first=first),"original file")
    # Compare every live record in the interrupted prefix, ignoring bytes beyond a path terminator.
    for off in range(0,len(partial),280):
        a,b=partial[off:off+280],expected[off:min(off+280,len(partial))]
        require(a[:256].split(b"\0")[0]==b[:256].split(b"\0")[0] and a[256:]==b[256:],"partial records")
    for name,row in (("recovery",after),("cold",cold)):
        require(row["source_sha256"]==media["source_sha256"] and
                row["template_sha256"]==media["template_sha256"],"modified input")
        require(row["table_prefix"]==sha(partial) and row["banks"]==2 and
                row["generation"]>=old["generation"]+2,"catalog")
        events=["M6_VOLUME_IMPORT_CHECK","M6_VOLUME_IMPORT_COMMITTED"] if name=="recovery" else []
        require(row["log"]==events+["M6_INSTALLED_VOLUME","M7_DESKTOP_READY build="+build],"boot")
    require(cold["generation"]>=after["generation"],"generation")
    for name,key in (("refused","negative"),("cut","interrupt"),("recovery","recovery"),("cold","cold")):
        trace=(root/(name+".txt")).read_text().splitlines()
        require("ENGINE_OS_KERNEL_ENTRY build="+build in trace and not any("KERNEL_PANIC" in s for s in trace),"kernel")
        require([s for s in trace if s.startswith(("M6_VOLUME","M6_INSTALLED","M7_DESKTOP_READY"))]==data[key]["log"],"trace")


validate(rows)
rejected={}
def reject(name,change):
    r=copy.deepcopy(rows)
    change(r)
    try:validate(r)
    except ValueError as ex:rejected[name]=str(ex)
    else:raise RuntimeError("Accepted "+name)


key=next(k for k,f in rows["before"]["entries"].items() if f["size"])
reject("wrong build",lambda r:r["results"].update(build_id="other"))
reject("no install",lambda r:r["results"].update(install=[]))
reject("no damaged byte",lambda r:r["negative"].update(new=r["negative"]["old"]))
reject("corruption accepted",lambda r:r["negative"]["log"].pop())
reject("no stop",lambda r:r["interrupt"].update(status="running"))
reject("wrong sector",lambda r:r["interrupt"].update(sector=0))
reject("no partial table",lambda r:r["interrupt"].update(partial_sha256=sha(bytes(len(partial)))))
reject("source changed",lambda r:r["cold"].update(source_sha256="changed"))
reject("template changed",lambda r:r["recovery"].update(template_sha256="changed"))
reject("lost file",lambda r:r["recovery"]["entries"].pop(key))
reject("altered content",lambda r:r["cold"]["entries"][key].update(sha256="changed"))
reject("missing second bank",lambda r:r["cold"].update(banks=1))
reject("no migration",lambda r:r["recovery"].update(log=r["cold"]["log"]))
reject("migration repeated",lambda r:r["cold"].update(log=r["recovery"]["log"]))
reject("stale table",lambda r:r["recovery"].update(generation=r["before"]["generation"]))
entries=list(rows["before"]["entries"].values())
print(json.dumps(dict(iso=rows["results"]["media"]["EngacerOS-M14LOCAL.iso"],
                      files=sum(f["kind"]==1 for f in entries),folders=sum(f["kind"]==2 for f in entries),
                      bytes=sum(f["size"] for f in entries),rejected=rejected),indent=2))
