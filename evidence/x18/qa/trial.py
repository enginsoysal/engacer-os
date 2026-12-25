from base import *
from helper261204_baseline_qemu import files,worker_output
import re,time,subprocess,tempfile,os
if not __debug__:raise RuntimeError('No -O')
name=sys.argv[1]
assert name in ('firefox','thunderbird','swap','rereview','none','seven','refuse','reboot')
h.media()
src=w/'base'
out=w/name
out.mkdir()
desktop.c.OUT=out
orig=h.load(src/'base.json')
work,disk,proof=h.copy_sparse(h.disk(src),'x18probe')
assert disk.resolve()!=h.disk(src).resolve()
assert proof['source_sha256']==proof['clone_sha256']==orig['disk']
(out/'disk').write_text(str(disk))
down='/Users/Owner/Downloads/'
target=down+'input.msi'
cases=h.load(w/'fixtures.json')
key={'refuse':'firefox','rereview':'thunderbird','reboot':'thunderbird','swap':'firefox'}.get(name,name)
if name=='seven':
    blob=Path('third_party/7zip/7z2606-x64.msi').read_bytes()
    assert h.sha(blob)=='6dc822569e777d9a3ecd5ffcbc22b55600af87e6c5d9810a64e8566cf5a4af9f'
else:
    blob=(w/'inputs'/(key+'.msi')).read_bytes()
    assert h.sha(blob)==cases[key]['sha256']
ref=None
if name in ('firefox','thunderbird','rereview','reboot'):
    with tempfile.TemporaryDirectory() as tmp:
        subprocess.run([os.environ.get('QA_7ZIP',r'C:/Program Files/7-Zip/7z.exe'),'x','-y',str(w/'inputs'/(key+'.msi')),'-o'+tmp,'Binary.WrappedExe'],check=True,stdout=subprocess.DEVNULL)
        ref=(Path(tmp)/'Binary.WrappedExe').read_bytes()
        assert len(ref)==cases[key]['stream_bytes'] and h.sha(ref)==cases[key]['stream']
data=dict(build=build,iso=iso,proof=proof,sha256=h.sha(blob),bytes=len(blob),target=target)
with disk.open('rb') as f:
    _,tree=h.catalog(f)
    clean(tree)
    assert sorted(tree)==orig['files']
vol=h.StoppedDisk(disk,h.library())
try:
    vol.put(target,blob)
    if name=='swap':
        repl=(w/'inputs/swap.msi').read_bytes()
        assert len(blob)==len(repl) and h.sha(repl)==cases['swap']['sha256']!=h.sha(blob)
        vol.put(down+'other.msi',repl)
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
                if '/InstallerStage/' in path and ref is not None:row.update(equal_to_7zip_stream=(ref==b))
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
            if name in ('swap','firefox','thunderbird','rereview','reboot'):
                assert 12015 in review['buttons']
                if name=='swap':
                    window=next(r for r in desktop.records(g) if r['app']==19)
                    desktop.focus(g,p,folder)
                    if files.selected(g)!=[target]:p.desktop(files.item(g,p,'input.msi'),True)
                    assert files.selected(g)==[target]
                    c.key(g,'f2')
                    p.drain()
                    data['selected']=files.selected(g)
                    data['dialog']=c.flag(g,'file_dialog_state11')
                    attempt=observe('rename')
                    assert 'close any app using it' in attempt['app']['notice'],attempt['app']
                    desktop.focus(g,p,window)
                    observe('returned')
                else:
                    p.desktop(12015,True)
                    staged=observe('stage')
                    assert 12016 in staged['buttons']
                    if name!='reboot':
                        start=len(g.log())
                        p.desktop(12000 if name=='rereview' else 12016,True)
                        if name=='rereview':waitjob(start)
                        observe('cleanup')
                        if name=='rereview':
                            p.desktop(12015,True)
                            observe('second')
                            p.desktop(12016,True)
                            observe('removed')
        except BaseException:
            shot(g,out,'failure')
            raise
finally:
    if vm.serial.exists():(out/'guest.log').write_bytes(vm.serial.read_bytes())
    data['after']=inspect()
    h.save(out/'observation.json',data)

if name=='reboot':
    assert data['stage']['disk']==data['after']
    work,disk,proof=h.copy_sparse(disk,'x18cold')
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
            p=ui.Pointer(g)
            p.drain()
            shot(g,out,'cold')
    finally:
        if vm.serial.exists():(out/'cold.log').write_bytes(vm.serial.read_bytes())
        data['cold']=inspect()
        h.save(out/'observation.json',data)

