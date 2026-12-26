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
work,disk,proof=h.copy_sparse(h.disk(src),'x26probe')
assert disk.resolve()!=h.disk(src).resolve()
assert proof['source_sha256']==proof['clone_sha256']==orig['disk']
(out/'disk').write_text(str(disk))
down='/Users/Owner/Downloads/'
docs='/Users/Owner/Documents/'
cases=h.load(w/'fixtures.json')
roots={k:'/Applications/Windows/'+cases[k]['product'] for k in ('tool','peer')}
data=dict(build=build,iso=iso,proof=proof)
with disk.open('rb') as f:
    _,tree=h.catalog(f)
    clean(tree)
    assert sorted(tree)==orig['files']
vol=h.StoppedDisk(disk,h.library())
try:
    for key in ('peer','tool'):
        blob=(w/'inputs'/(key+'.msi')).read_bytes()
        assert h.sha(blob)==cases[key]['sha256']
        vol.put(down+key+'.msi',blob)
    for k,item in cases['inputs'].items():
        vol.put(docs+k+'.asm',item['source'].encode())
finally:vol.close()
def inspect():
    with disk.open('rb') as f:
        gen,tree=h.catalog(f)
        hashes={}
        for path,entry in tree.items():
            if entry[3]==1:
                b=h.read(f,entry)
                row=dict(size=len(b),sha256=h.sha(b))
                if path.startswith(docs) and len(b)<200:row['hex']=b.hex()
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
def select(key):
    front(g,p)
    p.desktop(12208,True)
    entries=files.entries(g)
    registered=sorted((r for r in roots.values() if r in entries),key=lambda path:entries[path]['index'])
    p.desktop(12200+registered.index(roots[key]),True)
def launch(key,label,args=''):
    select(key)
    p.desktop(12301,True)
    choose_file(g,p,roots[key]+('/FASM.EXE' if key=='tool' else '/peer.exe'))
    if args:
        c.key(g,'tab')
        c.type_text(g,args)
        shot(g,out,'selected-'+label)
        return act(label,lambda:c.key(g,'ret'),args)
    result=act(label,lambda:p.desktop(54011,True,settle=False))
    assert ('Peer '+cases['seed']) in result['worker']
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
                    newapp('peer')
                    newapp('tool')
                if boot!=3:
                    for inp,dst in zip(('alpha','beta','broken'),('one','two','bad') if boot==1 else ('three','four','badagain')):
                        path=docs+dst+'.bin'
                        assert path not in snapshot()['files']
                        row=launch('tool',dst,'-m 8192 '+inp+'.asm '+dst+'.bin')
                        if inp=='broken':assert path not in row['disk']['files']
                        else:
                            n=cases['inputs'][inp]['n']
                            expected=struct.pack('<BHI',n%241,2*n+3,n*n-4)
                            assert row['disk']['hashes'][path]['hex']==expected.hex()
                            g.qmp('stop')
                            try:
                                with disk.open('rb') as f:
                                    _,tree=h.catalog(f)
                                    raw=h.read(f,tree[path])
                            finally:g.qmp('cont')
                            (out/(dst+'.bin')).write_bytes(raw)
                            assert raw==expected
                if boot>=2:launch('peer','peer-'+tag)
                if boot==2:
                    select('tool')
                    p.desktop(12002,True)
                    row=act('remove',lambda:p.desktop(12003,True,settle=False))
                    assert roots['tool'] not in row['disk']['files']
            except BaseException:
                shot(g,out,'failure-'+tag)
                raise
    finally:
        if vm.serial.exists():(out/(tag+'.log')).write_bytes(vm.log().encode())
        data[tag+'-end']=inspect()
        h.save(out/'observation.json',data)


