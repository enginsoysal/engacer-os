"""Offline X05 checks. Compare raw Ethernet frames with guest results."""
from pathlib import Path
import copy
import json
import re
import sys
from x04_report import fields, require


def validate(name,row,media):
    require(row["media"]==media["media"] and row["commit"]==media["commit"],"different build")
    log="\n".join(row["log"])
    require("M7_DESKTOP_READY build="+media["build_id"] in log and "M7_DHCP_CONFIGURED" in log,"boot")
    text=row["output"]
    host=row["host"]
    port=row["port"]
    question=b"".join(bytes([len(p)])+p.encode() for p in host.split("."))+b"\0\0\1\0\1"
    queries=set()
    replies=[]
    tcp=[]
    for stamp,direction,frame in row["events"]:
        data=bytes.fromhex(frame)
        if data[12:14]!=b"\x08\0":continue
        pkt=data[34:14+int.from_bytes(data[16:18],"big")]
        src=int.from_bytes(pkt[:2],"big")
        dst=int.from_bytes(pkt[2:4],"big")
        if data[23]==17 and 53 in (src,dst):
            msg=pkt[8:]
            require(msg[12:].startswith(question),"different question")
            if direction=="guest" and dst==53:queries.add((msg[:2],src))
            if direction=="peer" and src==53:
                require((msg[:2],dst) in queries,"unmatched DNS reply")
                replies.append(msg)
        if data[23]==6:
            tcp.append((direction,src,dst,pkt[13],data[30:34],pkt[(pkt[12]>>4)*4:]))
    require(queries and replies,"DNS missing")
    if name!="errors":
        require(row["client_sha256"]=="ab665efdf37f199eeabd00a698cf9f3cb3d474e4f2d954bcedc33014e743ebe7"
                and "pprof.exe bytes=13111296 source-fnv32=1180512232" in text,"original client")
        exits=[line for line in row["log"] if line.startswith("M142_CHILD_EXIT")]
        require(len(exits)==1 and exits[0].endswith(f'code=0x{row["code"]:016x}'),"child status")
    if name=="unknown":
        require(all(m[3]&15==3 for m in replies) and not tcp and not row["server"],"NXDOMAIN")
        require(row["code"]==2 and "M8_JOB_FAILED" in log and host in text and
                ("no such host" in text or "11001" in text),"client accepted unknown host")
        return
    address=bytes.fromhex(row["ip"])
    require(all(m[3]&15==0 and m.endswith(b"\0\4"+address) for m in replies),"DNS answer mismatch")
    require("M7_DNS_RESOLVED" in log and row["code"]==0 and "M8_JOB_DONE" in log,"job")
    require(tcp and all(addr==address for d,s,t,f,addr,b in tcp if d=="guest"),"wrong destination")
    if name=="named":
        rec,=row["server"]
        require(rec["request"]=="GET /"+row["args"][-1].split("/")[-1]+" HTTP/1.1","request path")
        data=bytes.fromhex(rec["body_hex"])
        require(any(d=="guest" and t==port and b.startswith((rec["request"]+"\r\n").encode())
                    and f"Host: {host}:{port}".encode() in b for d,s,t,f,addr,b in tcp),"missing request")
        require(any(d=="peer" and b.endswith(data) for d,s,t,f,addr,b in tcp),"response missing")
        profile=fields(data)
        require(profile[6][1].decode()==rec["label"] and rec["label"]+"/count" in text,"metric")
        require(fields(profile[2][0])[2]==[rec["value"]] and
                re.search(r"(?m)^\s*"+str(rec["value"])+r": 1\s*$",text),"sample")
        return
    values={key:int(n) for key,n in re.findall(r"(?m)^([a-z_]+)=(\d+)\s*$",text)}
    for key,n in dict(lookup=0,address=int.from_bytes(address,"little"),refusal=10061,cancel_request=1,
                      cancel=995,timeout=10060,retry=10061).items():
        require(values.get(key)==n,"wrong "+key)
    def count(side,p,mask):
        return sum(d==side and (t if d=="guest" else s)==p and f&mask==mask for d,s,t,f,a,b in tcp)
    require(count("peer",port,20)==2 and count("guest",port,2)==2,"refusal and retry")
    require(count("guest",port+1,2)>=1 and count("guest",port+1,4)==1,"cancel wire")
    require(count("guest",port+2,2)>=4 and not any(d=="peer" and s!=port for d,s,t,f,a,b in tcp),"timeout wire")


def main(root):
    read=lambda n:json.loads((root/(n+".json")).read_bytes())
    build=read("results")
    require(read("setup")["media"]==build["media"] and "M6_INSTALL_PASS" in read("setup")["install"],"install")
    rows={name:read(name) for name in ("named","unknown","errors")}
    for name,row in rows.items():validate(name,row,build)
    controls={}
    for change in ("wrong ISO","DNS removed","changed answer","altered output","NXDOMAIN accepted",
                   "refusal","cancel","timeout","missing reset","missing retries"):
        name="unknown" if change=="NXDOMAIN accepted" else "named" if change in (
            "wrong ISO","DNS removed","changed answer","altered output") else "errors"
        row=copy.deepcopy(rows[name])
        if change=="wrong ISO":row["media"]={}
        elif change=="DNS removed":
            row["events"]=[e for e in row["events"] if e[2][68:72]!="0035"]
        elif change=="changed answer":row["ip"]="00000000"
        elif change=="altered output":row["output"]=row["output"].replace(row["server"][0]["label"],"other")
        elif change=="NXDOMAIN accepted":
            row["code"]=0
            row["log"]=[s.replace("code=0x0000000000000002","code=0x0000000000000000") for s in row["log"]]
        elif change.startswith("missing"):
            mask=4 if change=="missing reset" else 2
            row["events"]=[e for e in row["events"] if not (e[1]=="guest" and e[2][46:48]=="06"
                           and int(e[2][94:96],16)&mask and int(e[2][72:76],16)==row["port"]+(1 if mask==4 else 2))]
        else:row["output"]=row["output"].replace(change+"=",change+"=999")
        try:validate(name,row,build)
        except ValueError as exc:controls[change]=str(exc)
        else:raise AssertionError(change)
    print(json.dumps(controls,indent=2))


if __name__=="__main__":
    main(Path(sys.argv[1]))
