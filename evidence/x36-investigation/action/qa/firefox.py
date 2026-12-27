from base import *
from helper261204_baseline_qemu import files,worker_output
import re,hashlib,time,subprocess,tempfile,struct
if not __debug__:raise RuntimeError('No -O')
msi=Path(sys.argv[1]).resolve()
expected=sys.argv[2]
name=sys.argv[3]
assert re.fullmatch('[a-z0-9-]+',name)
h.media()
src=w/'base'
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
ref=h.load(w/'reference.json')
assert expected==ref['msi']
with tempfile.TemporaryDirectory() as tmp:
    subprocess.run(['C:/Program Files/7-Zip/7z.exe','x','-y',msi,'Binary.WrappedExe','-o'+tmp],stdout=subprocess.DEVNULL,check=True)
    helper=(Path(tmp)/'Binary.WrappedExe').read_bytes()
    assert h.sha(helper)==ref['stream']
filename='Firefox Setup 160.0.1.msi'
down='/Users/Owner/Downloads'
target=down+'/'+filename
data=dict(build=build,iso=iso,proof=proof,sha256=expected,bytes=len(blob),target=target)
with disk.open('rb') as f:
    _,tree=h.catalog(f)
    clean(tree)
    assert sorted(tree)==orig['files']
import fixture1,shutil
scratch=w/'scratch'/'fixture'
if not scratch.exists():
    shutil.copytree('include',scratch/'include')
    shutil.copytree('kernel/storage',scratch/'kernel/storage')
fixture1.ROOT=scratch
vol=h.StoppedDisk(disk,h.library())
try:vol.put(target,blob)
finally:vol.close()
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
def identity():
    # Read just the foreground package fields and argument span. No writes.
    addr,size=ui.symbol('stage18',installed=True)
    n=ref['argsBytes']
    assert size>=1316+4097 and n==251
    b=b''.join(ui.memory(g,addr+i,min(256,1316+n+1-i)) for i in range(0,1316+n+1,256))
    z=lambda a:b[a:].split(b'\0',1)[0].decode('utf8','replace')
    seq,count=struct.unpack_from('<II',b,1308)
    return dict(name=z(1160),key=z(1233),sequence=seq,count=count,arguments=b[1316:].hex(),
                package=b[1064:1096].hex(),payload=b[1096:1128].hex(),root=z(552),
                cleared=not any(b[1064:]),symbolSize=size)
def observe(label):
    p.drain()
    shot(g,out,label)
    row=dict(app=files.app(g),buttons=[c[5] for c in files.controls(g) if 12000 <= c[5] < 12400])
    g.qmp('stop')
    try:
        row['disk']=inspect()
        row['identity']=identity()
    finally:g.qmp('cont')
    data[label]=row
    print(label,row['app'],row['buttons'],row['identity']['name'],row['identity']['count'],flush=True)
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
        limit=time.monotonic()+420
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
        p.desktop(12016,True)
        observe('cleanup')
        data['installed']=[k for k in files.entries(g) if k.lower().startswith('/applications/windows/')]
finally:
    if vm.serial.exists():(out/'guest.log').write_bytes(vm.serial.read_bytes())
data['after']=inspect()
data['added']=sorted(set(data['after']['files'])-set(data['before']['files']))
data['removed']=sorted(set(data['before']['files'])-set(data['after']['files']))
print(data['added'],data['removed'])
h.save(out/'observation.json',data)

