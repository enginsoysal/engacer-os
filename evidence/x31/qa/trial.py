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
work,disk,proof=h.copy_sparse(h.disk(src),'x31probe')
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
        blob=(w/'inputs'/(key+'.exe')).read_bytes()
        assert h.sha(blob)==cases[key]['sha256']
        vol.put(down+key+'.exe',blob)

finally:vol.close()
def inspect():
    with disk.open('rb') as f:
        gen,tree=h.catalog(f)
        hashes={}
        for path,entry in tree.items():
            if entry[3]==1:
                b=h.read(f,entry)
                row=dict(size=len(b),sha256=h.sha(b))
                if (path.startswith(docs) or path.startswith('/Applications/Windows/{')) and len(b)<32000:row['hex']=b.hex()
                hashes[path]=row
        return dict(generation=gen,files=sorted(tree),hashes=hashes,order=[k for k in tree if k.startswith('/Applications/Windows/{')])
data['before']=inspect()
h.save(out/'staged.json',data)
def snapshot():
    g.qmp('stop')
    try:return inspect()
    finally:g.qmp('cont')

def staged(label,key):
    limit=time.monotonic()+70
    while time.monotonic()<limit:
        segment=g.log()[data[label]['start']:]
        if 'M8_JOB_FAILED' in segment or 'M8_JOB_DONE' in segment:break
        if 'M142_CHILD_EXIT' in segment and any(k.startswith(roots[key]) and k.endswith('.pending/Drive/parent.bin') for k in files.entries(g)):
            row=data[label]
            row['pending']=snapshot()
            row['staged']=len(g.log())
            h.save(out/'observation.json',data)
            shot(g,out,label+'-pending')
            if key=='b':
                p.desktop(12008,True,settle=False)
            return
        time.sleep(.15)
    print(label,'stage missing',segment[-1400:],worker_output(g)[-500:],flush=True)
def act(label,trigger,key=None):
    start=len(g.log())
    data[label]=dict(boot=boot,start=start)
    trigger()
    g.wait('M8_CPL3_CREATED',start,45)
    if key:staged(label,key)
    limit=time.monotonic()+120
    while not re.search('M8_JOB_FAILED|M8_JOB_DONE',g.log()[start:]):
        if time.monotonic()>limit:raise TimeoutError(g.log()[-250:])
        time.sleep(.25)
    p.drain()
    shot(g,out,label)
    row=data[label]
    row.update(end=len(g.log()),worker=worker_output(g),disk=snapshot())
    print(label,row['worker'][-550:],g.log()[start:][-460:],flush=True)
    h.save(out/'observation.json',data)
    return row
def newapp(key):
    front(g,p)
    p.desktop(12013,True)
    p.desktop(54019,True)
    c.key(g,'ctrl','a')
    c.type_text(g,down[:-1])
    c.key(g,'ret')
    p.drain()
    choose_file(g,p,down+key+'.exe')
    p.desktop(54011,True)
    act('review-'+key,lambda:p.desktop(12000,True,settle=False))
    p.desktop(12001,True)
    row=act('install-'+key,lambda:p.desktop(12003,True,settle=False),key)
    assert 'pending' in row
    if key=='a':
        assert roots[key]+'/product.bin' in row['disk']['files']
    else:
        assert roots[key] not in row['disk']['files']
def launch():
    front(g,p)
    p.desktop(12208,True)
    p.desktop(12200,True)
    p.desktop(12301,True)
    path,=[k for k in files.entries(g) if k.startswith(roots['a']+'/.Engacer/Setup/') and k.endswith('/Drive/Demo.exe')]
    current=roots['a']
    for part in path[len(current)+1:].split('/')[:-1]:
        current+='/'+part
        choose_file(g,p,current)
        p.desktop(54011,True)
    choose_file(g,p,path)
    shot(g,out,'selected')
    row=act('launch',lambda:p.desktop(54011,True,settle=False))
    d=row['disk']['hashes']
    (out/'result.bin').write_bytes(bytes.fromhex(d[docs+'result.bin']['hex']))
for boot in (1,2,3):
    tag='boot'+str(boot)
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
                    newapp('a')
                    newapp('b')

                if boot==2:launch()
                if boot==3:shot(g,out,'restart')
            except BaseException:
                shot(g,out,'failure-'+tag)
                raise
    finally:
        if vm.serial.exists():(out/(tag+'.log')).write_bytes(vm.log().encode())
        data[tag+'-end']=inspect()
        h.save(out/'observation.json',data)
