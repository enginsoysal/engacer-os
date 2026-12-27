from base import *
from helper261204_baseline_qemu import files,worker_output
import re,hashlib,time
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
work,disk,proof=h.copy_sparse(h.disk(src),'x361browser')
assert disk.resolve()!=h.disk(src).resolve()
assert proof['source_sha256']==proof['clone_sha256']==orig['disk']
(out/'disk').write_text(str(disk))
blob=msi.read_bytes()
assert h.sha(blob)==expected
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
        return dict(generation=gen,files=sorted(tree),msi=h.sha(h.read(f,tree[target])))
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
        p=ui.Pointer(g)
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
        shot(g,out,'outcome')
        if 12003 in data['buttons']:
            start=len(g.log())
            p.desktop(12003,True,settle=False)
            g.wait('M8_CPL3_CREATED',start,90)
            limit=time.monotonic()+540
            while not re.search('M8_JOB_FAILED|M8_JOB_DONE',g.log()[start:]):
                if time.monotonic()>limit: raise TimeoutError(g.log()[-250:])
                time.sleep(.25)
            p.drain()
            data['installWorker']=worker_output(g)
            data['installApp']=files.app(g)
            shot(g,out,'installation')
        data['installed']=[k for k in files.entries(g) if k.lower().startswith('/applications/windows/')]
finally:
    if vm.serial.exists():(out/'guest.log').write_bytes(vm.serial.read_bytes())
data['after']=inspect()
data['added']=sorted(set(data['after']['files'])-set(data['before']['files']))
data['removed']=sorted(set(data['before']['files'])-set(data['after']['files']))
print(data['added'],data['removed'])
h.save(out/'observation.json',data)

