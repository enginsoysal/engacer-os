"""Exercise package-length handling only. The generated fixture is not a second application."""
import hashlib, json, os, struct, sys, traceback
from pathlib import Path
os.environ.setdefault("ENGACER12_IMAGE","EngacerOS-M14R2612161REMOVE")
sys.path.insert(0,"tests/m14")
from dll261205_qemu import A, ROOT, StoppedDisk, choose_file, desktop, files, front, install_system, library, task, ui

def grow(b):
    free,end=0xffffffff,0xfffffffe
    assert struct.unpack_from('<H',b,30)[0]==9 and struct.unpack_from('<I',b,72)[0]==0
    count=struct.unpack_from('<I',b,44)[0]
    ids=list(struct.unpack_from('<%dI'%count,b,76))
    fat=[]
    for i in ids:
        fat.extend(struct.unpack_from('<128I',b,512*(i+1)))
    start=len(b)//512-1
    total=17*2048
    n=(total+127)//128
    fat.extend([free]*(128*n-len(fat)))
    ids.extend(range(start,start+n-count))
    extra=list(range(ids[-1]+1,ids[-1]+1+(n-109+126)//127))
    data=bytearray(b.ljust((total+1)*512,b'\0'))
    assert extra[-1]<total
    struct.pack_into('<I',data,44,n)
    struct.pack_into('<II109I',data,68,extra[0],len(extra),*ids[:109])
    for k,i in enumerate(extra):
        tail=ids[109+k*127:109+(k+1)*127]
        struct.pack_into('<128I',data,(i+1)*512,*tail,*([free]*(127-len(tail))), (extra+[end])[k+1])
        fat[i]=0xfffffffc
    for i in ids: fat[i]=0xfffffffd
    for k,i in enumerate(ids):struct.pack_into('<128I',data,(i+1)*512,*fat[k*128:(k+1)*128])
    return bytes(data)

interrupt="--interrupt" in sys.argv
failure="--failed-service" in sys.argv
registration="--registration" in sys.argv or failure
fixture=ROOT/"build/2612161-combined/registration-control.msi"
source=fixture.read_bytes() if registration else grow((ROOT/'third_party/7zip/7z2606-x64.msi').read_bytes())
path='/Users/Owner/Downloads/cache-control.msi'
manifest=json.loads(ui.manifest_path12().read_text())
digest=hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
assert digest==manifest['artifacts'][ui.IMAGE12+'.iso']['sha256']
work=ui.q.new_work('m2612161-msi-cache-control')
out=ROOT/'build/2612161-combined'/('cache-'+work.name)
out.mkdir(parents=True)
desktop.c.OUT=out
disk=ui.q.sparse_disk(work/'owned.img',2*1024**3)
report=dict(interrupted=interrupt,scope=__doc__,iso_sha256=digest,build_id=manifest['build_id'],fixture_sha256=hashlib.sha256(source).hexdigest(),bytes=len(source),passed=False)
if registration:
    report["scope"]="Synthetic service registration and removal only"
    service=fixture.with_suffix(".txt").read_text(encoding="ascii")
    report["service"]=service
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
    guest=ui.guest(work/name,disk,media='installed',ready='M7_DESKTOP_READY',ram=128)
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
        if failure:
            mark=len(g.log())
            p.desktop(12003,True,settle=False)
            g.wait("M8_JOB_FAILED",mark,timeout=600)
            trace=g.log()[mark:]
            assert "M142_CHILD_CREATED" in trace and "M8_JOB_DONE" not in trace,trace[-1300:]
            assert A+"/product.bin" not in files.entries(g)
            report["failed_start_trace"]=trace[-1600:]
            report["scope"]="Non-service executable must fail activation before publication"
        elif interrupt:
            mark=len(g.log())
            p.desktop(12003,True,settle=False)
            g.wait('Verifying installed application ownership.',mark,timeout=600)
            g.qmp('stop')
            journal=A+'/.EngacerMSI/transaction.bin'
            assert journal in files.entries(g) and A+'/product.bin' not in files.entries(g)
            assert 'M8_JOB_DONE' not in g.log()[mark:]
            try:g.qmp('quit')
            except (EOFError,OSError):pass
        else:
            report['install']=task(g,p,12003,timeout=600)
            assert A+'/product.bin' in files.entries(g)
    if interrupt:
        data=ui.s.s.document(disk,journal,512*1024)
        assert data
        report['journal_sha256']=hashlib.sha256(data).hexdigest()
    assert ui.s.s.document(disk,A+'/.EngacerMSI/source.msi',len(source))==source
    report['cache_matches']=True
    if registration:
        report["values"]=service_registry()
        assert report["values"]==dict(imagepath=r"C:\Program Files\7-Zip\7z.exe",type=16,start=3,errorcontrol=1,displayname="Registration control",description="Demand-start test")
    with boot('remove-msi') as g:
        assert 'M7_DESKTOP_READY build='+manifest['build_id'] in g.log()
        if interrupt:assert journal in files.entries(g) and A+'/product.bin' not in files.entries(g)
        p=ui.Pointer(g)
        front(g,p)
        p.desktop(12208,True)
        p.desktop(12200,True)
        p.desktop(12002,True)
        report['remove']=task(g,p,12003,timeout=600)
        assert not any(x==A or x.startswith(A+'/') for x in files.entries(g))
    if interrupt:
        with boot('cold-check') as g:
            assert 'M7_DESKTOP_READY build='+manifest['build_id'] in g.log()
            assert not any(x==A or x.startswith(A+'/') for x in files.entries(g))
    if registration:assert not service_registry()
    report['passed']=True
except Exception:
    report['error']=traceback.format_exc()
    raise
finally:
    (out/'results.json').write_text(json.dumps(report,indent=2))
    print(report,flush=True)
