from base import *
from helper261204_baseline_qemu import files,worker_output,front,choose_file
import re,time,struct,shutil,fixture1
if not __debug__:raise RuntimeError('No -O')
h.media()
src=w/'base'
out=w/'trial'
out.mkdir(exist_ok=True)
desktop.c.OUT=out
orig=h.load(src/'base.json')
docs='/Users/Owner/Documents/'
down='/Users/Owner/Downloads'
source=down+'/meter.msi'
fixture=h.load(w/'fixtures.json')
root='/Applications/Windows/'+fixture['product']
meta=root+'/.EngacerMSI/'
counter='/Data/Windows/InstallGenerations/'+fixture['product']
scratch=w/'scratch'/'fixture'
if not scratch.exists():
    shutil.copytree('include',scratch/'include')
    shutil.copytree('kernel/storage',scratch/'kernel/storage')
fixture1.ROOT=scratch

def inspect():
    with disk.open('rb') as f:
        gen,tree=h.catalog(f)
        hashes={}
        for path,entry in tree.items():
            if entry[3]==1:
                b=h.read(f,entry)
                row=dict(size=len(b),sha256=h.sha(b))
                if (path.startswith(docs) or path.startswith(root+'/') or path==counter) and len(b)<48000:
                    if path==counter or path.endswith(('staging.bin','transaction.bin','product.bin','finalize.bin','result.bin','seed.bin')):
                        row['hex']=b.hex()
                hashes[path]=row
        return dict(generation=gen,files=sorted(tree),hashes=hashes)
def save():h.save(out/(phase+'.json'),data)
def snapshot():
    g.qmp('stop')
    try:return inspect()
    finally:g.qmp('cont')
def stats(label):
    device,=[item for item in g.qmp('query-blockstats') if item.get('device')=='target']
    row=dict(label=label,clock=time.monotonic_ns(),stats=device['stats'])
    data['io'].append(row)
def sample():
    with disk.open('rb') as f:
        generation,tree=h.catalog(f)
    partial=sum(1 for path in tree if path.startswith(meta+'stage/'))
    promoted=sum(1 for leaf in fixture['files'] if root+'/'+leaf in tree)
    marker=[name for name in ('staging.bin','transaction.bin','finalize.bin') if meta+name in tree]
    row=dict(generation=generation,staged=partial,promoted=promoted,marker=marker)
    if not data['catalog'] or data['catalog'][-1]!=row:data['catalog'].append(row)
    if phase=='writing':return marker==['staging.bin'] and 4<=partial<21 and not promoted
    if phase=='promoting':return marker==['transaction.bin'] and 4<=promoted<21 and partial>0
    return False
def cut():
    at=len(g.log())
    stats('before-install')
    data['installStart']=at
    p.desktop(12003,True,settle=False)
    limit=time.monotonic()+210
    while time.monotonic()<limit:
        segment=g.log()[at:]
        if 'M8_JOB_' in segment:raise RuntimeError('Terminal before cut '+segment[-500:])
        if phase=='ready':
            if 'MSI_COMMIT_READY pid=' in segment:break
            time.sleep(.002)
        elif sample():break
    else:raise TimeoutError(g.log()[-500:])
    g.qmp('stop')
    data['status']=g.qmp('query-status')
    stats('paused')
    sample()
    data['paused']=inspect()
    print(phase,'pause',data['catalog'][-1],data['status'],flush=True)
    save()
    # Hard power loss of this owned QEMU only. No quit, shutdown, sync or boot callback.
    g.process.kill()
    data['exit']=g.process.wait(timeout=30)
    assert data['exit']!=0
    data['afterCut']=inspect()
    data['cutSha']=h.digest(disk)
    save()
    assert data['paused']==data['afterCut'] and 'M8_JOB_' not in g.log()[at:]
    assert root+'/product.bin' not in data['afterCut']['files']
    for path,row in data['afterCut']['hashes'].items():
        if path.startswith(meta) and path.endswith(('staging.bin','transaction.bin','finalize.bin')):
            (out/(phase+'-'+path.split('/')[-1])).write_bytes(bytes.fromhex(row['hex']))
def act(label,trigger):
    start=len(g.log())
    trigger()
    g.wait('M8_CPL3_CREATED',start,90)
    limit=time.monotonic()+360
    while not re.search('M8_JOB_FAILED|M8_JOB_DONE',g.log()[start:]):
        if time.monotonic()>limit:raise TimeoutError(g.log()[-250:])
        time.sleep(.20)
    p.drain()
    shot(g,out,phase+'-'+label)
    row=dict(boot=boot,start=start,end=len(g.log()),worker=worker_output(g),disk=snapshot())
    print(phase,label,row['worker'][-200:],g.log()[start:][-104:],flush=True)
    data[label]=row
    save()
    assert 'M8_JOB_DONE code=0x0000000000000000' in g.log()[start:],label
def review(label):
    c.key(g,'esc')
    desktop.close_all(g,p)
    desktop.launch(g,p,'files',1)
    files.visit(g,p,down)
    row=files.item(g,p,'meter.msi')
    act(label,lambda:files.double(g,p,row))
def controls():
    p.drain()
    return sorted(r[5] for r in files.controls(g) if 12000<=r[5]<12400)
def recover():
    front(g,p)
    p.desktop(12208,True)
    data['inventory']=controls()
    if 12200 in data['inventory']:p.desktop(12200,True)
    else:review('lookup')
    before=controls()
    if 12003 in before and 12004 in before:
        p.desktop(12004,True)
    data['selected']=controls()
    shot(g,out,phase+'-selected')
    save()
    assert 12002 in data['selected'],data['selected']
    p.desktop(12002,True)
    assert 12003 in controls()
    act('recover',lambda:p.desktop(12003,True,settle=False))
    if phase!='ready':
        assert root not in data['recover']['disk']['files']
        review('reviewAgain')
        act('retry',lambda:p.desktop(12003,True,settle=False))
    front(g,p)
    p.desktop(12208,True)
    p.desktop(12200,True)
    p.desktop(12301,True)
    choose_file(g,p,root+'/measure.exe')
    act('launch',lambda:p.desktop(54011,True,settle=False))
    (out/(phase+'-result.bin')).write_bytes(bytes.fromhex(data['launch']['disk']['hashes'][docs+'result.bin']['hex']))
for phase in (sys.argv[1:] or ('writing','promoting','ready')):
    assert phase in ('writing','promoting','ready')
    assert not (out/(phase+'.json')).exists(),phase
    work,disk,proof=h.copy_sparse(h.disk(src),'x34'+phase)
    assert disk.resolve()!=h.disk(src).resolve()
    assert proof['source_sha256']==proof['clone_sha256']==orig['disk']
    (out/(phase+'.disk')).write_text(str(disk))
    data=dict(phase=phase,build=build,iso=iso,proof=proof,io=[],catalog=[])
    with disk.open('rb') as f:
        _,tree=h.catalog(f)
        clean(tree)
        assert sorted(tree)==orig['files']
    vol=h.StoppedDisk(disk,h.library())
    try:
        blob=(w/'inputs/meter.msi').read_bytes()
        assert h.sha(blob)==fixture['sha256']
        vol.put(source,blob)
        vol.put(docs+'seed.bin',(w/'seed.bin').read_bytes())
    finally:vol.close()
    data['before']=inspect()
    save()
    for boot in (1,2,3):
        tag='boot'+str(boot)
        if boot==2:
            data['restartSha']=h.digest(disk)
            assert data['restartSha']==data['cutSha']
        vm=ui.guest(work/tag,disk,media='installed',ready='M7_DESKTOP_READY',ram=512,extra=['-cpu','max,x2apic=off,rdrand=on'])
        ui.s.normal_boot(vm)
        assert not any('.iso' in s.lower() or 'blkdebug' in s for s in vm.args)
        print(phase,tag,flush=True)
        try:
            with vm as g:
                g.sock.settimeout(45)
                assert 'M7_DESKTOP_READY build='+build in g.log()
                p=ui.Pointer(g)
                c=desktop.c
                try:
                    p.drain()
                    data[tag+'-begin']=snapshot()
                    stats(tag+'-begin')
                    if boot==1:
                        review('review')
                        cut()
                    if boot==2:recover()
                    if boot==3:shot(g,out,phase+'-restart')
                    if boot!=1:stats(tag+'-end')
                except BaseException:
                    if g.process.poll() is None:shot(g,out,phase+'-failure-'+tag)
                    raise
        finally:
            if vm.serial.exists():(out/(phase+'-'+tag+'.log')).write_bytes(vm.log().encode())
            data[tag+'-end']=inspect()
            save()

