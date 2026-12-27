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
work,disk,proof=h.copy_sparse(h.disk(src),'x32probe')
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
    seeds=(w/'seed.bin').read_bytes()
    for i,tag in enumerate(('a32','b64','a64','b32')):
        vol.put(docs+'seed'+tag+'.bin',seeds[4*i:4*i+4])
finally:vol.close()
def inspect():
    with disk.open('rb') as f:
        gen,tree=h.catalog(f)
        hashes={}
        for path,entry in tree.items():
            if entry[3]==1:
                b=h.read(f,entry)
                row=dict(size=len(b),sha256=h.sha(b))
                if (path.startswith(docs) or '/.Engacer/' in path) and len(b)<9000:row['hex']=b.hex()
                hashes[path]=row
        return dict(generation=gen,files=sorted(tree),hashes=hashes)
data['before']=inspect()
h.save(out/'staged.json',data)
def snapshot():
    g.qmp('stop')
    try:return inspect()
    finally:g.qmp('cont')
def act(label,trigger,args=''):
    start=len(g.log())
    trigger()
    g.wait('M8_CPL3_CREATED',start,45)
    limit=time.monotonic()+240
    while not re.search('M8_JOB_FAILED|M8_JOB_DONE',g.log()[start:]):
        if time.monotonic()>limit:raise TimeoutError(g.log()[-250:])
        time.sleep(.25)
    p.drain()
    shot(g,out,label)
    row=dict(boot=boot,start=start,end=len(g.log()),args=args,worker=worker_output(g),disk=snapshot())
    print(label,row['worker'][-550:],g.log()[start:][-460:],flush=True)
    data[label]=row
    h.save(out/'observation.json',data)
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

def begin(tag):
    key=tag[0]
    p.desktop(12208,True)
    entries=files.entries(g)
    registered=sorted((r for r in roots.values() if r in entries),key=lambda path:entries[path]['index'])
    p.desktop(12200+registered.index(roots[key]),True)
    p.desktop(12301,True)
    choose_file(g,p,roots[key]+'/reader'+tag[1:]+'.exe')
    shot(g,out,'selected-'+tag)
    start=len(g.log())
    p.desktop(54011,True,settle=False)
    g.wait('W8_TASK pid=',start,60)
    print(tag,'started',flush=True)
    return start
def pair(left,right):
    front(g,p)
    row=dict(boot=boot,left=left,right=right,start=begin(left))
    data[left+'-'+right]=row
    limit=time.monotonic()+120
    while docs+'ready'+left+'.bin' not in files.entries(g):
        if time.monotonic()>limit or 'M142_ROOT_EXIT' in g.log()[row['start']:]:
            raise RuntimeError(g.log()[-1200:])
        time.sleep(.2)
    row['middle']=snapshot()
    h.save(out/'observation.json',data)
    p.drain()
    row['second']=begin(right)
    limit=time.monotonic()+150
    while 'W8_TASK_EXIT' not in g.log()[row['second']:] or 'M142_ROOT_EXIT' not in g.log()[row['second']:]:
        if time.monotonic()>limit or 'M8_JOB_FAILED' in g.log()[row['start']:]:
            raise RuntimeError(g.log()[-1200:])
        time.sleep(.2)
    p.drain()
    shot(g,out,'after-'+left+'-'+right)
    row.update(end=len(g.log()),disk=snapshot())
    h.save(out/'observation.json',data)
    for tag in (left,right):
        for prefix in ('record','opened','ready'):
            name=prefix+tag+'.bin'
            raw=bytes.fromhex(row['disk']['hashes'][docs+name]['hex'])
            (out/name).write_bytes(raw)
            print(name,len(raw),h.sha(raw),flush=True)
for boot in (1,2,3,4):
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

                if boot==2:pair('a32','b64')
                if boot==3:pair('a64','b32')
                if boot==4:shot(g,out,'restart')
            except BaseException:
                shot(g,out,'failure-'+tag)
                raise
    finally:
        if vm.serial.exists():(out/(tag+'.log')).write_bytes(vm.log().encode())
        data[tag+'-end']=inspect()
        h.save(out/'observation.json',data)
