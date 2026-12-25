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
work,disk,proof=h.copy_sparse(h.disk(src),'x19probe')
assert disk.resolve()!=h.disk(src).resolve()
assert proof['source_sha256']==proof['clone_sha256']==orig['disk']
(out/'disk').write_text(str(disk))
down='/Users/Owner/Downloads/'
target=down+'input.msi'
cases=h.load(w/'fixtures.json')
key=name
blob=(w/'inputs'/(key+'.msi')).read_bytes()
assert h.sha(blob)==cases[key]['sha256']
data=dict(build=build,iso=iso,proof=proof,sha256=h.sha(blob),bytes=len(blob),target=target)
with disk.open('rb') as f:
    _,tree=h.catalog(f)
    clean(tree)
    assert sorted(tree)==orig['files']
vol=h.StoppedDisk(disk,h.library())
try:
    vol.put(target,blob)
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
vm=ui.guest(work/name,disk,media='installed',ready='M7_DESKTOP_READY',ram=512,extra=['-cpu','max,x2apic=off,rdrand=on'])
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
            if name=='elevated':
                assert 12003 not in review['buttons']
                sys.exit(0)
            assert 12003 in review['buttons']
            start=len(g.log())
            p.desktop(12003,True,settle=False)
            if name=='interrupt':
                g.wait('MSI_CHILD_STARTED pid=',start,100)
                deadline=time.monotonic()+12
                while cases[name]['output'] not in worker_output(g):
                    if time.monotonic()>deadline:raise TimeoutError(worker_output(g)[-500:])
                    time.sleep(.05)
                g.qmp('stop')
                assert 'MSI_CHILD_FINISHED' not in g.log()[start:]
                shot(g,out,'powercut')
                data['cut']=dict(worker=worker_output(g),disk=inspect())
            else:
                waitjob(start)
                end=observe('end')
                if name in ('exit7','mismatch'):
                    assert 12002 in end['buttons']
                    p.desktop(12002,True)
                    assert 12003 in observe('confirm')['buttons']
                    start=len(g.log())
                    p.desktop(12003,True,settle=False)
                    waitjob(start)
                    observe('recovered')
        except BaseException:
            shot(g,out,'failure')
            raise
finally:
    if vm.serial.exists():(out/'guest.log').write_bytes(vm.serial.read_bytes())
    data['after']=inspect()
    h.save(out/'observation.json',data)

if name=='interrupt':
    from helper261204_baseline_qemu import front
    assert data['cut']['disk']==data['after']
    data['interrupted_sha256']=h.digest(disk)
    work,disk,proof=h.copy_sparse(disk,'x19cold')
    data['cold_proof']=proof
    (out/'cold-disk').write_text(str(disk))
    assert inspect()==data['after']
    vm=ui.guest(work/'cold',disk,media='installed',ready='M7_DESKTOP_READY',ram=512,extra=['-cpu','max,x2apic=off,rdrand=on'])
    ui.s.normal_boot(vm)
    assert not any('.iso' in s.lower() or 'blkdebug' in s for s in vm.args)
    try:
        with vm as g:
            g.sock.settimeout(45)
            assert 'M7_DESKTOP_READY build='+build in g.log()
            p=PatientPointer(g)
            front(g,p)
            assert 12208 in observe('cold')['buttons']
            p.desktop(12208,True)
            if 12200 in observe('inventory')['buttons']:
                p.desktop(12200,True)
            else:
                desktop.close_all(g,p)
                desktop.launch(g,p,'files',1)
                files.visit(g,p,down[:-1])
                start=len(g.log())
                files.double(g,p,files.item(g,p,'input.msi'))
                waitjob(start)
            actions=observe('selected')['buttons']
            if 12003 in actions and 12004 in actions:
                p.desktop(12004,True)
                actions=observe('back')['buttons']
            assert 12002 in actions
            p.desktop(12002,True)
            assert 12003 in observe('confirm')['buttons']
            start=len(g.log())
            p.desktop(12003,True,settle=False)
            waitjob(start)
            observe('recovered')
            desktop.close_all(g,p)
            desktop.launch(g,p,'files',1)
            files.visit(g,p,down[:-1])
            row=files.item(g,p,'input.msi')
            start=len(g.log())
            files.double(g,p,row)
            waitjob(start)
            assert 12003 in observe('retry')['buttons']
            start=len(g.log())
            p.desktop(12003,True,settle=False)
            waitjob(start)
            observe('end')
    finally:
        if vm.serial.exists():(out/'cold.log').write_bytes(vm.serial.read_bytes())
        data['final']=inspect()
        h.save(out/'observation.json',data)
