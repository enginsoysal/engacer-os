"""Independent original MSI install check. Exits nonzero on any failure."""
import hashlib, json, os, struct, sys, traceback
from pathlib import Path
os.environ.setdefault("ENGACER12_IMAGE","EngacerOS-M14R2612161ACT")
sys.path.insert(0,"tests/m14")
from dll261205_qemu import A, ROOT, StoppedDisk, choose_file, desktop, files, front, install_system, library, task, ui

from helper261204_baseline_qemu import worker_output
A="/Applications/Windows/{F80619D6-BF85-4A25-A7F3-E5EC229125DB}"
fixture=ROOT/"build/2612161-combined/otelcol_0.167.0_windows_x64.msi"
source=fixture.read_bytes()
assert hashlib.sha256(source).hexdigest()=="47ab5f495f4f0523673282cc1263a1b9d7ed877a941ef78a7220c78d6da1cded"
path="/Users/Owner/Downloads/"+fixture.name
service="otelcol"
manifest=json.loads(ui.manifest_path12().read_text())
digest=hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
assert digest==manifest['artifacts'][ui.IMAGE12+'.iso']['sha256']
work=ui.q.new_work('m2612161-msi-otel')
out=ROOT/'build/2612161-combined'/('otel-'+work.name)
out.mkdir(parents=True)
desktop.c.OUT=out
disk=ui.q.sparse_disk(work/'owned.img',2*1024**3)
report=dict(scope=__doc__,iso_sha256=digest,build_id=manifest['build_id'],fixture_sha256=hashlib.sha256(source).hexdigest(),bytes=len(source),passed=False)
def event_log():
    v=StoppedDisk(disk,library())
    try: paths=[e.path.decode() for e in v.volume.entries if e.kind==1 and e.path.startswith((A+"/.Engacer/AppData/").encode()) and e.path.endswith(b"/Application.events")]
    finally:v.close()
    records=[]
    for path in paths:
        data=ui.s.s.document(disk,path,16*1024*1024)
        while data:
            magic,length,stamp,event,payload,kind,category,count,units=struct.unpack_from("<IIQIIHHHH",data)
            assert magic==0x31545645 and 32+2*units+payload<=length<=len(data)
            fields=data[32:length-payload].decode("utf-16le").split("\0")
            assert len(fields)==count+2 and fields[-1]=="" and len(fields[0])+1==units
            records.append(dict(stamp=stamp,id=event,kind=kind,source=fields[0],messages=fields[1:-1]))
            data=data[length:]
    return records
def service_registry():
    records={}
    prefix=(A+'/.Engacer/Registry/').encode()
    vol=StoppedDisk(disk,library())
    try:
        paths=[e.path.decode() for e in vol.volume.entries if e.kind==1 and e.path.startswith(prefix)]
    finally:vol.close()
    for entry in paths:
        raw=ui.s.s.document(disk,entry,4096)
        if raw[:8]!=struct.pack("<Q",0x315652454734314d):continue
        key=raw[272:1040].split(b"\0")[0].decode()
        if key.lower()!="system\\currentcontrolset\\services\\"+service.lower():continue
        kind,n=struct.unpack_from("<II",raw,8)
        assert len(raw)==1552+n
        name=raw[1040:1296].split(b"\0")[0].decode().lower()
        assert name not in records and kind in (1,4)
        records[name]=struct.unpack("<I",raw[1552:])[0] if kind==4 else raw[1552:].decode("utf-16le").rstrip("\0")
    return records
print(work,out,flush=True)
def boot(name):
    guest=ui.guest(work/name,disk,media='installed',ready='M7_DESKTOP_READY',ram=512)
    guest.args.extend(["-cpu","max,x2apic=off,rdrand=on"])
    ui.s.normal_boot(guest)
    return guest
try:
    install_system(work,disk,out)
    v=StoppedDisk(disk,library())
    try:v.put(path,source)
    finally:v.close()
    with boot('install-msi') as g:
        assert 'M7_DESKTOP_READY build='+manifest['build_id'] in g.log()
        p=ui.Pointer(g)
        front(g,p)
        p.desktop(12013,True)
        p.desktop(54019,True)
        desktop.c.key(g,'ctrl','a')
        desktop.c.type_text(g,'/Users/Owner/Downloads')
        desktop.c.key(g,'ret')
        p.drain()
        choose_file(g,p,path)
        p.desktop(54011,True)
        assert files.app(g)['path']==path
        report['review']=task(g,p,12000)
        desktop.c.shot(g,'review')
        p.desktop(12001,True)
        mark=len(g.log())
        try:
            report["install"]=task(g,p,12003,timeout=1200)
        finally:
            report["trace"]="\n".join(line for line in g.log()[mark:].splitlines() if not line.startswith("M8_PROGRESS"))
            report["worker"]=worker_output(g)[-3000:]
        assert "M142_CHILD_CREATED" in report["trace"]
        assert "state=0x0000000000000004 error=0x0000000000000000" in report["trace"]
        assert "M142_CHILD_EXIT" not in report["trace"]
        assert "panic:" not in report["install"]
        assert A+"/product.bin" in files.entries(g)
    assert ui.s.s.document(disk,A+'/.EngacerMSI/source.msi',len(source))==source
    report["values"]=service_registry()
    assert report["values"]["start"]==2
    for name in ("config.yaml","otelcol.exe"):
        original=(fixture.with_suffix("").with_name(fixture.stem+"-inspect")/name).read_bytes()
        data=ui.s.s.document(disk,A+"/"+name,len(original))
        assert data==original
        report[name]=hashlib.sha256(data).hexdigest()
    report["passed"]=True
except Exception:
    report['error']=traceback.format_exc()
    report['events']=event_log()
    raise
finally:
    (out/'results.json').write_text(json.dumps(report,indent=2))
    print(report,flush=True)
