"""Cross-check host traffic with the guest console and reject altered evidence."""
import copy
import hashlib
import json
from pathlib import Path
import re
import sys


def require(ok,why):
    if not ok:
        raise ValueError(why)


def fields(data):
    """Decode the varints and length-delimited fields of this minimal profile."""
    stream=iter(data)
    def integer(b):
        value=b&127
        shift=7
        while b&128:
            b=next(stream)
            value|=(b&127)<<shift
            shift+=7
        return value
    result={}
    for b in stream:
        key=integer(b)
        require(key&7 in (0,2),"unexpected profile wire type")
        value=integer(next(stream))
        if key&7:
            value=bytes(next(stream) for _ in range(value))
        result.setdefault(key>>3,[]).append(value)
    return result


def verify(rows,build):
    paths=set()
    samples=set()
    for name,row in rows.items():
        require(row["media"]==build["media"] and row["commit"]==build["commit"],"media mismatch")
        require(len(row["server"])==1,"missing exchange")
        request=row["server"][0]
        path=row["args"][-1].split("/")[-1]
        require(path not in paths and request["request"]==f"GET /{path} HTTP/1.1","request mismatch")
        paths.add(path)
        data=bytes.fromhex(request["body_hex"])
        require(hashlib.sha256(data).hexdigest()==request["sha256"],"wrong wire digest")
        require(row["client_sha256"]=="ab665efdf37f199eeabd00a698cf9f3cb3d474e4f2d954bcedc33014e743ebe7"
                and "pprof.exe bytes=13111296 source-fnv32=1180512232" in row["output"],"client missing")
        exits=[line for line in row["log"] if line.startswith("M142_CHILD_EXIT")]
        require(len(exits)==1 and exits[0].endswith(f'code=0x{row["code"]:016x}'),"child status mismatch")
        log="\n".join(row["log"])
        require("M7_DHCP_CONFIGURED" in log and "M7_DESKTOP_READY build="+build["build_id"] in log,"boot")
        if name=="invalid":
            require(data==b"\xff\xff\xff" and row["code"] and "M8_JOB_FAILED" in log and
                    "unrecognized profile format" in row["output"],"invalid response not rejected")
            continue
        require(not row["code"] and "M8_JOB_DONE" in log,"client error")
        label=request["label"]
        require(label.encode() in data and label not in samples and label+"/count" in row["output"],"wrong metric")
        profile=fields(data)
        require(profile[6]==[b"",label.encode(),b"count"] and fields(profile[1][0])=={1:[1],2:[2]}
                and fields(profile[2][0])=={1:[1],2:[request["value"]]},"sample differs from wire")
        samples.add(label)
        require(re.search(r"(?m)^\s*"+str(request["value"])+r": 1\s*$",row["output"]),"wrong sample")
    require(len(samples)==2 and len({r["client_sha256"] for r in rows.values()})==1,"inconsistent runs")


def main(root):
    build=json.loads((root/"results.json").read_bytes())
    rows={name:json.loads((root/(name+".json")).read_bytes()) for name in ("first","second","invalid")}
    setup=json.loads((root/"setup.json").read_bytes())
    require(setup["media"]==build["media"] and "M6_INSTALL_PASS" in setup["install"],"install")
    verify(rows,build)
    rejected={}
    for change in ("replayed output","altered request","changed ISO","missing server","invalid accepted","invented value"):
        bad=copy.deepcopy(rows)
        if change=="replayed output":bad["second"]["output"]=bad["first"]["output"]
        if change=="altered request":bad["first"]["server"][0]["request"]="GET / HTTP/1.1"
        if change=="changed ISO":bad["first"]["media"]["EngacerOS-M14LOCAL.iso"]["sha256"]="0"*64
        if change=="missing server":bad["first"]["server"]=[]
        if change=="invalid accepted":bad["invalid"]["code"]=0
        if change=="invented value":
            rec=bad["first"]["server"][0]
            bad["first"]["output"]=bad["first"]["output"].replace(str(rec["value"]),str(rec["value"]+1))
            rec["value"]+=1
        try:verify(bad,build)
        except ValueError as exc:rejected[change]=str(exc)
        else:raise AssertionError(change)
    print(json.dumps(rejected,indent=2))


if __name__=="__main__":
    main(Path(sys.argv[1]))
