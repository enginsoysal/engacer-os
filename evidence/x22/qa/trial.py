from base import *
from helper261204_baseline_qemu import files,worker_output
import re,time,subprocess,tempfile,os
if not __debug__:raise RuntimeError('No -O')
name=sys.argv[1]
h.media()
src=w/'base'
out=w/name
out.mkdir()
desktop.c.OUT=out
orig=h.load(src/'base.json')
work,disk,proof=h.copy_sparse(h.disk(src),'x22probe')
assert disk.resolve()!=h.disk(src).resolve()
assert proof['source_sha256']==proof['clone_sha256']==orig['disk']
(out/'disk').write_text(str(disk))
down='/Users/Owner/Downloads/'
target=down+'input.msi'
cases=h.load(w/'fixtures.json')
key=name
blob=(w/'inputs'/key/'orbit.msi').read_bytes()
assert h.sha(blob)==cases[key]['sha256']
data=dict(build=build,iso=iso,proof=proof,sha256=h.sha(blob),bytes=len(blob),target=target)
with disk.open('rb') as f:
    _,tree=h.catalog(f)
    clean(tree)
    assert sorted(tree)==orig['files']
vol=h.StoppedDisk(disk,h.library())
try:
    vol.put(target,blob)
    for filename,digest in cases[key]['data'].items():
        block=(w/'inputs'/key/filename).read_bytes()
        assert h.sha(block)==digest
        vol.put('/Users/Owner/Documents/'+filename,block)
finally:vol.close()
def inspect():
    with disk.open('rb') as f:
        gen,tree=h.catalog(f)
        hashes={}
        for path,entry in tree.items():
            if entry[3]==1:
                b=h.read(f,entry)
                row=dict(size=len(b),sha256=h.sha(b))
                if '/InstallGenerations/' in path and len(b)==8:row.update(counter=int.from_bytes(b,'little'))
                hashes[path]=row
        return dict(generation=gen,files=sorted(tree),hashes=hashes)
data['before']=inspect()
h.save(out/'staged.json',data)
vm=ui.guest(work/'install',disk,media='installed',ready='M7_DESKTOP_READY',ram=512,extra=['-cpu','max,x2apic=off,rdrand=on'])
ui.s.normal_boot(vm)
assert not any('.iso' in s.lower() or 'blkdebug' in s for s in vm.args)
print('Boot',name,flush=True)
def observe(label):
    p.drain()
    shot(g,out,label)
    row=dict(buttons=[c[5] for c in files.controls(g) if 12000 <= c[5] < 12400],
        app=files.app(g),worker=worker_output(g))
    print(name,label,row['app'],row['buttons'],row['worker'][-400:],flush=True)
    g.qmp('stop')
    try:
        row['disk']=inspect()
        row['added']=sorted(set(row['disk']['files'])-set(data['before']['files']))
        print(name,label,row['added'],flush=True)
    finally:g.qmp('cont')
    data[label]=row
    h.save(out/'observation.json',data)
    return row
def waitjob(start):
    g.wait('M8_CPL3_CREATED',start,90)
    limit=time.monotonic()+540
    while not re.search('M8_JOB_FAILED|M8_JOB_DONE',g.log()[start:]):
        if time.monotonic()>limit:raise TimeoutError(g.log()[-250:])
        time.sleep(.25)
    p.drain()
try:
    with vm as g:
        g.sock.settimeout(45)
        assert 'M7_DESKTOP_READY build='+build in g.log()
        class PatientPointer(ui.Pointer):
            # A synchronous multi-MiB write can take several minutes under TCG.
            def drain(self):
                for i in range(5):
                    try:return super().drain()
                    except TimeoutError as e:
                        if i==4 or 'previous pointer edge' not in str(e):raise
                        print(name,'still waiting for pointer consumption',i+1,flush=True)
        p=PatientPointer(g)
        c=desktop.c
        try:
            p.drain()
            c.key(g,'esc')
            desktop.close_all(g,p)
            folder=desktop.launch(g,p,'files',1)
            files.visit(g,p,down[:-1])
            row=files.item(g,p,'input.msi')
            shot(g,out,'downloads')
            start=len(g.log())
            files.double(g,p,row)
            waitjob(start)
            review=observe('review')
            assert 12003 in review['buttons']
            start=len(g.log())
            p.desktop(12003,True,settle=False)
            waitjob(start)
            end=observe('end')
            root='/Applications/Windows/'+cases[key]['product']
            assert root+'/product.bin' in end['disk']['files']
            for f,sha in cases[key]['files'].items():assert end['disk']['hashes'][root+'/'+f]['sha256']==sha
        except BaseException:
            shot(g,out,'failure')
            raise
finally:
    if vm.serial.exists():(out/'install.log').write_bytes(vm.serial.read_bytes())
    data['after']=inspect()
    h.save(out/'observation.json',data)
vm=ui.guest(work/'run',disk,media='installed',ready='M7_DESKTOP_READY',ram=512,extra=['-cpu','max,x2apic=off,rdrand=on'])
ui.s.normal_boot(vm)
assert not any('.iso' in s.lower() or 'blkdebug' in s for s in vm.args)
try:
    with vm as g:
        g.sock.settimeout(45)
        assert 'M7_DESKTOP_READY build='+build in g.log()
        p=ui.Pointer(g)
        c=desktop.c
        try:
            p.drain()
            c.key(g,'esc')
            desktop.close_all(g,p)
            desktop.launch(g,p,'windows apps',19)
            p.desktop(12208,True)
            p.desktop(12200,True)
            p.desktop(12301,True)
            row=files.entries(g)[root+'/parent.exe']['index']
            p.desktop(55000+row,True)
            shot(g,out,'selected')
            marker=len(g.log())
            p.desktop(54011,True,settle=False)
            waitjob(marker)
            data['worker']=worker_output(g)
            print('output',data['worker'][-2400:],flush=True)
            print(g.log()[marker:][-3000:],flush=True)
            shot(g,out,'result')
        except BaseException:
            shot(g,out,'failure-run')
            raise
finally:
    if vm.serial.exists():(out/'guest.log').write_bytes(vm.serial.read_bytes())
    data['final']=inspect()
    with disk.open('rb') as f:
        _,tree=h.catalog(f)
        for file in ['input.bin','guard.bin','output.bin']:
            path='/Users/Owner/Documents/'+file
            if path in tree:(out/file).write_bytes(h.read(f,tree[path]))
    h.save(out/'observation.json',data)

