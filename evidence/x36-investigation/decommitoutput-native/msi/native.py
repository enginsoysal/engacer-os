import sys,inspect

from base import *
fn=inspect.getclosurevars(ui.symbol.__wrapped__).nonlocals['base']
dev=Path('../dev36')
b=Path('build/m14-native')
build=(b/'INIT.BIN').read_bytes()[16:48].decode()
print('developer boot without ISO',build,flush=True)
maps=fn.__globals__['MAPS74']
fn.__globals__['MAPS74']={k:(b/'kernel.map').read_text() for k in (True,False)}
ui.symbol.cache_clear()
from helper261204_baseline_qemu import files,worker_output
import re,hashlib,time,subprocess,tempfile,struct
if not __debug__:raise RuntimeError('No -O')
msi=Path(sys.argv[1]).resolve()
ref=h.load(w/'reference.json')['seal'+msi.stem]
expected=ref['msi']
name=sys.argv[3]
assert re.fullmatch('[a-z0-9-]+',name)

src=Path(sys.argv[2])
out=w/name
out.mkdir()
desktop.c.OUT=out
orig=h.load(src/'base.json')
work,disk,proof=h.copy_sparse(h.disk(src),'x367browser')
assert disk.resolve()!=h.disk(src).resolve()
assert proof['source_sha256']==proof['clone_sha256']==orig['disk']
(out/'disk').write_text(str(disk))
blob=msi.read_bytes()
assert h.sha(blob)==expected
assert expected==ref['msi']
with tempfile.TemporaryDirectory() as tmp:
    subprocess.run(['C:/Program Files/7-Zip/7z.exe','x','-y',msi,'Binary.WrappedExe','-o'+tmp],stdout=subprocess.DEVNULL,check=True)
    helper=(Path(tmp)/'Binary.WrappedExe').read_bytes()
    assert h.sha(helper)==ref['stream']
filename=ref['filename']
down='/Users/Owner/Downloads'
target=down+'/'+filename
data=dict(build=build,baseline_iso=iso,proof=proof,sha256=expected,bytes=len(blob),target=target)
with disk.open('rb') as f:
    _,tree=h.catalog(f)
    clean(tree)
    assert sorted(tree)==orig['files']
from volumeqa import capacity
data['test_volume']=capacity(disk)
import fixture1,shutil
scratch=w/'scratch'/'fixture'
if not scratch.exists():
    shutil.copytree('include',scratch/'include')
    shutil.copytree('kernel/storage',scratch/'kernel/storage')
fixture1.ROOT=scratch
vol=h.StoppedDisk(disk,h.library())
try:
    vol.put(target,blob)
    for vpath,relative in [('/System/Windows/runtime8.elf','WINDOWS8.ELF'),('/System/Windows/Installer/msi.dll','msi147/msi.dll'),('/System/Windows/Installer/msiexec.exe','msi147/msiexec.exe')]:
        vol.put(vpath,(Path("build/m14-native")/relative).read_bytes())
finally:vol.close()
assert disk.name=='owned.img' and disk.resolve()!=h.disk(src).resolve()
esp=(dev/'esp.bin').read_bytes()
with disk.open('r+b') as f:
    f.seek(10240*512)
    assert f.read(3)==esp[:3]
    assert len(esp)<32*1024*1024
    f.seek(10240*512);f.write(esp)
    f.seek(10240*512);assert f.read(len(esp))==esp
    # Test fixture only. Pair each valid install record with the newly
    # compiled kernel ID. No system-install or upgrade claim.
    import zlib
    paired=0
    for sector in (41,42):
        f.seek(sector*512)
        r=bytearray(f.read(512))
        if r[:8]!=b'ENGINEI6':continue
        assert r[24:56]==orig['build'].encode() and zlib.crc32(r[:508])==int.from_bytes(r[508:],'little')
        r[24:56]=build.encode()
        r[508:]=zlib.crc32(r[:508]).to_bytes(4,'little')
        f.seek(sector*512);f.write(r)
        paired+=1
    assert paired
    data['development_record_count']=paired
def inspect():
    with disk.open('rb') as f:
        gen,tree=h.catalog(f)
        assert h.read(f,tree[target])==blob
        hashes={}
        for path,entry in tree.items():
            if entry[3]!=1:continue
            b=h.read(f,entry)
            info=dict(size=len(b),sha256=h.sha(b))
            if '/InstallerStage/' in path:info['exactPayload']=b==helper
            if '/InstallGenerations/' in path:info['generation']=int.from_bytes(b,'little')
            hashes[path]=info
        return dict(generation=gen,files=sorted(tree),hashes=hashes,msi=hashes[target]['sha256'])
def observe(label):
    p.drain()
    shot(g,out,label)
    row=dict(app=files.app(g),buttons=[c[5] for c in files.controls(g) if 12000 <= c[5] < 12400])
    g.qmp('stop')
    try:
        row['disk']=inspect()

    finally:g.qmp('cont')
    data[label]=row
    print(label,row['app'],row['buttons'],flush=True)
    h.save(out/'observation.json',data)
    return row
data['before']=inspect()
h.save(out/'staged.json',data)
vm=ui.guest(work/name,disk,media='installed',ready='M7_DESKTOP_READY',ram=512,extra=['-cpu','max,x2apic=off,rdrand=on'])
ui.s.normal_boot(vm)
assert not any('.iso' in s.lower() or 'blkdebug' in s for s in vm.args)
print('Boot',name,flush=True)
try:
    with vm as g:
        g.sock.settimeout(45)
        assert 'M7_DESKTOP_READY build='+build in g.log()
        class PatientPointer(ui.Pointer):
            def drain(self):
                for i in range(10):
                    try:return super().drain()
                    except TimeoutError as e:
                        if i==9 or 'previous pointer edge' not in str(e):raise
                        print(name,'waiting for write',i+1,flush=True)
        p=PatientPointer(g)
        p.drain()
        desktop.c.key(g,'esc')
        desktop.close_all(g,p)
        desktop.launch(g,p,'files',1)
        files.visit(g,p,down)
        row=files.item(g,p,filename)
        shot(g,out,'downloads')
        start=len(g.log())
        files.double(g,p,row)
        print('Opened',name,flush=True)
        g.wait('M8_CPL3_CREATED',start,90)
        limit=time.monotonic()+1600
        while not re.search('M8_JOB_FAILED|M8_JOB_DONE',g.log()[start:]):
            if time.monotonic()>limit:raise TimeoutError(g.log()[-250:])
            time.sleep(.25)
        p.drain()
        data['buttons']=[c[5] for c in files.controls(g) if 12000 <= c[5] < 12400]
        data['app']=files.app(g)
        data['worker']=worker_output(g)
        print(data['app'],data['worker'][-330:],flush=True)
        review=observe('review')
        assert 12015 in review['buttons'] and 12003 not in review['buttons']
        p.desktop(12015,True)
        staged=observe('stage')
        assert 12016 in staged['buttons']
        assert 12017 in staged['buttons']
        begin=len(g.log())
        p.desktop(12017,True)
        print('clicked Run staged installer',flush=True)
        data['run_started']=True
        for i in range(7200):
            log=g.log()[begin:]
            if re.search('M8_JOB_FAILED|M8_JOB_DONE',log):break
            if i>=12 and 'M8_CPL3_CREATED' not in log:break
            if i%120==0:
                print(i//2, "seconds",len(log),log.count("api=SetFileTime"),log[-125:],flush=True)
            time.sleep(.5)
        print(g.log()[begin:][-780:],flush=True)
        observe('launch')
        data["runtime_output"]=worker_output(g);print(data["runtime_output"][-1200:],flush=True)
        data['installed']=[k for k in files.entries(g) if k.lower().startswith('/applications/windows/')]
finally:
    if vm.serial.exists():(out/'guest.log').write_bytes(vm.serial.read_bytes())
data['after']=inspect()
data['added']=sorted(set(data['after']['files'])-set(data['before']['files']))
data['removed']=sorted(set(data['before']['files'])-set(data['after']['files']))
print(len(data['added']),len(data['removed']))
h.save(out/'observation.json',data)

