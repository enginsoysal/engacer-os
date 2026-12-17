"""Verify X06 certificate properties, handshakes, server records and guest observations."""
import copy
from datetime import datetime
import hashlib
from ipaddress import ip_address
import json
from pathlib import Path
import re
import sys
from cryptography import x509
from cryptography.x509.oid import ExtendedKeyUsageOID
from x04_report import fields, require

cases=("first","second","untrusted","wrongip","expired")


def validate(name,row,media):
    require(all(row[key]==media[key] for key in ("commit","media","build_id")),"media")
    log="\n".join(row["log"])
    require("M7_DESKTOP_READY build="+media["build_id"] in log and "M7_DHCP_CONFIGURED" in log,"boot")
    text=row["output"]
    require(row["client_sha256"]=="79120d65f4519e3f5b62c3215eb2a7e5f8347c892f45fec8c449cefa7c3a1c8e"
            and "pprof.exe bytes=15273984 source-fnv32=3015954328" in text,"client")
    args=row["args"]
    require(args[:-1]==["-raw","-symbolize=none",r"-tls_ca=C:\Program Files\7-Zip\anchor.pem"]
            and re.fullmatch(r"https://10\.0\.2\.2:\d+/[0-9a-f]{24}",args[-1]),"HTTPS parameters")
    require(args[-1] in text,"guest URL")
    exits=[s for s in row["log"] if s.startswith("M142_CHILD_EXIT")]
    require(len(exits)==1 and exits[0].endswith(f'code=0x{row["code"]:016x}'),"child status")
    tls=row["tls"]
    anchor,issuer,leaf=[x509.load_pem_x509_certificate(tls[k].encode()) for k in ("trusted","issuer","leaf")]
    anchor.verify_directly_issued_by(anchor)
    issuer.verify_directly_issued_by(issuer)
    leaf.verify_directly_issued_by(issuer)
    now=datetime.fromisoformat(tls["at"])
    for root in (anchor,issuer):
        require(root.not_valid_before_utc<=now<=root.not_valid_after_utc and
                root.extensions.get_extension_for_class(x509.BasicConstraints).value.ca,"root")
    require((issuer!=anchor)==(name=="untrusted"),"issuer")
    require(leaf.not_valid_before_utc<=now and (leaf.not_valid_after_utc<now)==(name=="expired"),"validity")
    require(ExtendedKeyUsageOID.SERVER_AUTH in leaf.extensions.get_extension_for_class(x509.ExtendedKeyUsage).value,"EKU")
    ips=leaf.extensions.get_extension_for_class(x509.SubjectAlternativeName).value.get_values_for_type(x509.IPAddress)
    require((ip_address("10.0.2.2") not in ips)==(name=="wrongip"),"SAN")
    sessions=tls["handshakes"]
    require(len(sessions)==1,"handshake missing or repeated")
    if name not in ("first","second"):
        require("error" in sessions[0] and not row["server"],"HTTP after rejection")
        require(row["code"]==2 and row["state"]==3 and "M8_JOB_FAILED" in log,"accepted bad certificate")
        cause={"wrongip":"not 10.0.2.2","expired":"certificate has expired","untrusted":"unknown authority"}[name]
        require("x509:" in text and cause in text,"wrong rejection")
        return
    require(sessions[0].get("version") in ("TLSv1.2","TLSv1.3") and sessions[0]["cipher"],"unencrypted")
    require(row["code"]==0 and row["state"]==2 and "M8_JOB_DONE" in log,"client error")
    require(len(row["server"])==1,"request count")
    rec=row["server"][0]
    require(rec["request"]=="GET /"+args[-1].split("/")[-1]+" HTTP/1.1","request path")
    data=bytes.fromhex(rec["body_hex"])
    require(hashlib.sha256(data).hexdigest()==rec["sha256"],"response digest")
    profile=fields(data)
    require(profile[6][1].decode()==rec["label"] and rec["label"]+"/count" in text,"metric")
    require(fields(profile[2][0])[2]==[rec["value"]] and
            re.search(r"(?m)^\s*"+str(rec["value"])+r": 1\s*$",text),"sample")


def main(root):
    read=lambda n:json.loads((root/(n+".json")).read_bytes())
    build=read("results")
    require(read("setup")["media"]==build["media"] and "M6_INSTALL_PASS" in read("setup")["install"],"install")
    rows={n:read(n) for n in cases}
    for name,row in rows.items():validate(name,row,build)
    require(len({r["args"][-1] for r in rows.values()})==5,"URL reused")
    require(len({rows[k]["server"][0]["label"] for k in cases[:2]})==2,"metric reused")
    controls={}
    for change in ("wrong ISO","plain HTTP","no handshake","replayed output","altered sample","HTTP after rejection",
                   "wrong CA","wrong endpoint","wrong date","success on expiry"):
        name={"HTTP after rejection":"untrusted","wrong CA":"untrusted","wrong endpoint":"wrongip",
              "wrong date":"expired","success on expiry":"expired"}.get(change,"first")
        r=copy.deepcopy(rows[name])
        if change=="wrong ISO":r["media"]={}
        elif change=="plain HTTP":r["args"][-1]=r["args"][-1].replace("https:","http:")
        elif change=="no handshake":r["tls"]["handshakes"]=[]
        elif change=="replayed output":r["output"]=rows["second"]["output"].replace(rows["second"]["args"][-1],r["args"][-1])
        elif change=="altered sample":r["server"][0]["value"]+=1
        elif change=="HTTP after rejection":r["server"]=rows["first"]["server"]
        elif change=="wrong CA":r["tls"]["trusted"]=r["tls"]["issuer"]
        elif change in ("wrong endpoint","wrong date"):r["tls"]=rows["first"]["tls"]
        else:
            r["code"]=0
            r["log"]=[s.replace("code=0x0000000000000002","code=0x0000000000000000") for s in r["log"]]
        try:validate(name,r,build)
        except ValueError as exc:controls[change]=str(exc)
        else:raise AssertionError(change)
    print(json.dumps(controls,indent=2))


if __name__=="__main__":
    main(Path(sys.argv[1]))
