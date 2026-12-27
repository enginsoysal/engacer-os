from base import *
from helper261204_baseline_qemu import files,worker_output,front,choose_file
import re,time,struct
if not __debug__:raise RuntimeError('No -O')
h.media()
src=w/'base'
out=w/'trial'
out.mkdir(exist_ok=True)
desktop.c.OUT=out
orig=h.load(src/'base.json')
controlled='live' in sys.argv
if controlled:
    data=h.load(out/'observation.json')
    work,disk,proof=h.copy_sparse(Path((out/'baseline.disk').read_text()),'x35live')
    assert proof['clone_sha256']==proof['source_sha256']==data['baselineHash']
    data['liveClone']=proof
    (out/'live.disk').write_text(str(disk))
else:
    work,disk,proof=h.copy_sparse(h.disk(src),'x35probe')
if not controlled:
    assert disk.resolve()!=h.disk(src).resolve()
    assert proof['source_sha256']==proof['clone_sha256']==orig['disk']
    (out/'disk').write_text(str(disk))
down='/Users/Owner/Downloads/'
docs='/Users/Owner/Documents/'
fixture=h.load(w/'fixtures.json')
cases=fixture
roots={k:'/Applications/Windows/'+cases[k]['product'] for k in cases}
if not controlled:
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
    
    finally:vol.close()
def inspect():
    with disk.open('rb') as f:
        gen,tree=h.catalog(f)
        hashes={}
        for path,entry in tree.items():
            if entry[3]==1:
                b=h.read(f,entry)
                row=dict(size=len(b),sha256=h.sha(b))
                if ('/.Engacer/Registry/' in path or '/InstallGenerations/' in path or path.endswith(('/data.bin','/product.bin'))) and len(b)<9000:row['hex']=b.hex()
                hashes[path]=row
        return dict(generation=gen,files=sorted(tree),hashes=hashes)
if not controlled:data['before']=inspect()
def snapshot():
    g.qmp('stop')
    try:return inspect()
    finally:g.qmp('cont')


def act(label,trigger,hold=False):
    start=len(g.log())
    row=dict(boot=boot,start=start)
    data[label]=row
    print(label,'start',flush=True)
    trigger()
    g.wait('M8_CPL3_CREATED',start,50)
    if hold:
        limit=time.monotonic()+70
        while not re.search(r'(?m)^A (?:[0-9a-f]{8} ){8}[0-9a-f]{8}',worker_output(g)):
            if time.monotonic()>limit or 'M8_JOB_' in g.log()[start:]:raise RuntimeError(worker_output(g))
            time.sleep(.1)
        row['initial']=worker_output(g)
        row['active']=snapshot()
        row['at']=len(g.log())
        h.save(out/'observation.json',data)
        if controlled:
            from debug import reserve
            row['transition']=reserve(g,roots['a1'])
            deadline=time.monotonic()+15
            counter='/Data/Windows/InstallGenerations/'+cases['a1']['product']
            while True:
                time.sleep(.15)
                row['advanced']=snapshot()
                if row['advanced']['hashes'][counter]['hex']!=row['active']['hashes'][counter]['hex']:break
                if time.monotonic()>deadline:raise TimeoutError('No durable transition')
            h.save(out/'observation.json',data)
    limit=time.monotonic()+300
    while not re.search('M8_JOB_FAILED|M8_JOB_DONE',g.log()[start:]):
        if time.monotonic()>limit:raise TimeoutError(g.log()[-250:])
        time.sleep(.18)
    p.drain()
    shot(g,out,label)
    row.update(end=len(g.log()),worker=worker_output(g),disk=snapshot())
    print(label,row['worker'][-430:],g.log()[start:][-114:],flush=True)
    h.save(out/'observation.json',data)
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

def launch(label,key,hold=False):
    select(key)
    p.desktop(12301,True)
    choose_file(g,p,roots[key]+('/hold.exe' if hold else '/read.exe'))
    return act(label,lambda:p.desktop(54011,True,settle=False),hold)
for boot in ((4,) if controlled else (1,2,3)):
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
                    newapp('a1')
                    newapp('b')
                    launch('control','a1',True)
                    launch('peer1','b')
                if boot==2:
                    select('a1')
                    p.desktop(12002,True)
                    act('remove',lambda:p.desktop(12003,True,settle=False))
                    launch('peer2','b')
                    newapp('a2')
                    launch('new','a2')
                    launch('peer3','b')
                if boot==3:
                    launch('cold','a2')
                    launch('peer4','b')
                if boot==4:
                    launch('old','a1',True)
                    launch('fresh','a1')
                    launch('peer5','b')
            except BaseException:
                shot(g,out,'failure-'+tag)
                raise
    finally:
        if vm.serial.exists():(out/(tag+'.log')).write_bytes(vm.log().encode())
        data[tag+'-end']=inspect()
        h.save(out/'observation.json',data)
    if boot==1:
        _,clone,receipt=h.copy_sparse(disk,'x35baseline')
        assert receipt['clone_sha256']==receipt['source_sha256']
        (out/'baseline.disk').write_text(str(clone))
        data['baselineHash']=receipt['clone_sha256']
        h.save(out/'observation.json',data)

