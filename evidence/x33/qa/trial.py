from base import *
from helper261204_baseline_qemu import files,worker_output,front,choose_file
import re,time,struct
if not __debug__:raise RuntimeError('No -O')
h.media()
src=w/'base'
out=w/'trial'
out.mkdir()
desktop.c.OUT=out
orig=h.load(src/'base.json')
work,disk,proof=h.copy_sparse(h.disk(src),'x33probe')
assert disk.resolve()!=h.disk(src).resolve()
assert proof['source_sha256']==proof['clone_sha256']==orig['disk']
(out/'disk').write_text(str(disk))
down='/Users/Owner/Downloads/'
docs='/Users/Owner/Documents/'
fixture=h.load(w/'fixtures.json')
cases=fixture
roots={k:'/Applications/Windows/'+cases[k]['product'] for k in cases}
data=dict(build=build,iso=iso,proof=proof)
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
try:
    for key in cases:
        blob=(w/'inputs'/(key+'.msi')).read_bytes()
        assert h.sha(blob)==cases[key]['sha256']
        vol.put(down+key+'.msi',blob)
    vol.put(docs+'seed.bin',(w/'seed.bin').read_bytes())
finally:vol.close()
def inspect():
    with disk.open('rb') as f:
        gen,tree=h.catalog(f)
        hashes={}
        for path,entry in tree.items():
            if entry[3]==1:
                b=h.read(f,entry)
                row=dict(size=len(b),sha256=h.sha(b))
                if (path.startswith(docs) or path.endswith('/product.bin') or '/maintenance/' in path) and len(b)<9000:row['hex']=b.hex()
                hashes[path]=row
        return dict(generation=gen,files=sorted(tree),hashes=hashes)
data['before']=inspect()
h.save(out/'staged.json',data)
def snapshot():
    g.qmp('stop')
    try:return inspect()
    finally:g.qmp('cont')

def slots():
    address,size=ui.symbol('spaces142',installed=True)
    return {str(i):a for i,(a,) in enumerate(struct.iter_unpack('<Q',ui.memory(g,address,size))) if a}
def act(label,trigger):
    start=len(g.log())
    row=dict(boot=boot,start=start,liveBefore=slots())
    data[label]=row
    print(label,'start',flush=True)
    trigger()
    g.wait('M8_CPL3_CREATED',start,50)
    limit=time.monotonic()+360
    while not re.search('M8_JOB_FAILED|M8_JOB_DONE',g.log()[start:]):
        if time.monotonic()>limit:raise TimeoutError(g.log()[-250:])
        if label=='reject' and 'staged' not in row:
            with disk.open('rb') as f:
                _,catalog=h.catalog(f)
            if roots['a1']+'/.EngacerMSI/maintenance/sample.dll' in catalog:
                row['staged']=snapshot()
                row['at']=len(g.log())
                row['slotsDuring']=slots()
                print(label,'staged',flush=True)
            else:time.sleep(.03)
        else:time.sleep(.18)
    p.drain()
    shot(g,out,label)
    row.update(end=len(g.log()),worker=worker_output(g),disk=snapshot(),liveAfter=slots())
    print(label,row['worker'][-350:],g.log()[start:][-114:],flush=True)
    h.save(out/'observation.json',data)
    if label not in ('reject','damaged'):
        assert 'M8_JOB_DONE code=0x0000000000000000' in g.log()[start:],label
    return row
def newapp(key):
    c.key(g,'esc')
    desktop.close_all(g,p)
    desktop.launch(g,p,'files',1)
    files.visit(g,p,down[:-1])
    row=files.item(g,p,key+'.msi')
    act('review-'+key,lambda:files.double(g,p,row))
    row=act('install-'+key,lambda:p.desktop(12003,True,settle=False))
    root=roots[key]
    assert root+'/product.bin' in row['disk']['files']
    for f,sha in cases[key]['files'].items():assert row['disk']['hashes'][root+'/'+f]['sha256']==sha
def select(key):
    front(g,p)
    p.desktop(12208,True)
    entries=files.entries(g)
    registered=sorted(set(r for r in roots.values() if r in entries),key=lambda path:entries[path]['index'])
    p.desktop(12200+registered.index(roots[key]),True)
def launch(label,leaf='measure.exe'):
    key='a1' if leaf=='measure.exe' else 'b'
    select(key)
    p.desktop(12301,True)
    choose_file(g,p,roots[key]+'/'+leaf)
    return act(label,lambda:p.desktop(54011,True,settle=False))
def update(key,label):
    front(g,p)
    p.desktop(12013,True)
    p.desktop(54019,True)
    c.key(g,'ctrl','a')
    c.type_text(g,down[:-1])
    c.key(g,'ret')
    p.drain()
    choose_file(g,p,down+key+'.msi')
    p.desktop(54011,True)
    act('review-'+key,lambda:p.desktop(12000,True,settle=False))
    p.desktop(12303,True)
    act(label,lambda:p.desktop(12003,True,settle=False))
def remove_one():
    import ctypes
    lib=h.library(('remove',))
    vol=h.StoppedDisk(disk,lib)
    target=roots['a1']+'/sample.dll'
    try:assert lib.v6_remove(ctypes.byref(vol.volume),target.encode())==0
    finally:vol.close()
    d=inspect()
    assert target not in d['files']
    data['missing']=d
    h.save(out/'observation.json',data)
for boot in (1,2,3,4):
    tag='boot'+str(boot)
    if boot==2:remove_one()
    vm=ui.guest(work/tag,disk,media='installed',ready='M7_DESKTOP_READY',ram=512,extra=['-cpu','max,x2apic=off,rdrand=on'])
    ui.s.normal_boot(vm)
    assert not any('.iso' in s.lower() or 'blkdebug' in s for s in vm.args)
    print(tag,flush=True)
    try:
        with vm as g:
            g.sock.settimeout(45)
            assert 'M7_DESKTOP_READY build='+build in g.log()
            p=ui.Pointer(g)
            c=desktop.c
            try:
                p.drain()
                data[tag+'-begin']=snapshot()
                if boot==1:
                    newapp('a1')
                    newapp('b')

                    launch('start1','start.exe')
                    launch('original')
                    update('a2','update')
                    launch('updated')
                    launch('stop1','stop.exe')
                if boot==2:
                    launch('start2','start.exe')
                    launch('damaged')
                    select('a1')
                    p.desktop(12302,True)
                    act('repair',lambda:p.desktop(12003,True,settle=False))
                    launch('repaired')
                    update('a3','reject')
                    launch('preserved')
                    launch('stop2','stop.exe')
                if boot==3:
                    launch('start3','start.exe')
                    row=launch('cold')
                    launch('stop3','stop.exe')
                    for i in range(6):
                        name='result%d.bin'%i
                        (out/name).write_bytes(bytes.fromhex(row['disk']['hashes'][docs+name]['hex']))
                if boot==4:shot(g,out,'restart')
            except BaseException:
                shot(g,out,'failure-'+tag)
                raise
    finally:
        if vm.serial.exists():(out/(tag+'.log')).write_bytes(vm.log().encode())
        data[tag+'-end']=inspect()
        h.save(out/'observation.json',data)
