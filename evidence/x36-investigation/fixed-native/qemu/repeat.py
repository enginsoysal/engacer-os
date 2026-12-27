import sys,inspect

from base import *
fn=inspect.getclosurevars(ui.symbol.__wrapped__).nonlocals['base']
dev=Path('../dev36')
b=Path('build/m14-native')
build=(b/'INIT.BIN').read_bytes()[16:48].decode()
print('developer boot without ISO',build,flush=True)
maps=fn.__globals__['MAPS74']
fn.__globals__['MAPS74']={k:(b/'kernel.map').read_text() for k in (True,False)}
ui.symbol.cache_clear()
from helper261204_baseline_qemu import files,worker_output
import re,hashlib,time,subprocess,tempfile,struct
if not __debug__:raise RuntimeError('No -O')
from helper261204_baseline_qemu import front,choose_file
name=sys.argv[3]
assert name=='repeatpages'
reject=name=='outsidepages'
inputs=Path(sys.argv[1])
src=Path(sys.argv[2])
out=dev/name
out.mkdir()
desktop.c.OUT=out
orig=h.load(src/'base.json')
work,disk,proof=h.copy_sparse(h.disk(src),'x367browser')
assert disk.resolve()!=h.disk(src).resolve()
assert proof['source_sha256']==proof['clone_sha256']==orig['disk']
(out/'disk').write_text(str(disk))
down='/Users/Owner/Downloads/'
docs='/Users/Owner/Documents/'
cases=h.load(inputs.parent/'fixtures.json')
roots={k:'/Applications/Windows/'+cases[k]['product'] for k in ('pages',)}
data=dict(build=build,baseline_iso=iso,proof=proof)
with disk.open('rb') as f:
    _,tree=h.catalog(f)
    clean(tree)
    assert sorted(tree)==orig['files']
import fixture1,shutil
scratch=dev/name/'independent'/'fixture'
if not scratch.exists():
    shutil.copytree('include',scratch/'include')
    shutil.copytree('kernel/storage',scratch/'kernel/storage')
fixture1.ROOT=scratch
vol=h.StoppedDisk(disk,h.library())
try:
    for key in ('pages',):
        blob=(inputs/(key+'.msi')).read_bytes()
        assert h.sha(blob)==cases[key]['sha256']
        vol.put(down+key+'.msi',blob)
    challenge=(inputs/'challenge.bin').read_bytes()
    assert h.sha(challenge)==cases['challenge']
    vol.put(docs+'challenge.bin',challenge)
    for vpath,relative in [('/System/Windows/runtime8.elf','WINDOWS8.ELF'),('/System/Windows/Installer/msi.dll','msi147/msi.dll'),('/System/Windows/Installer/msiexec.exe','msi147/msiexec.exe')]:
        vol.put(vpath,(b/relative).read_bytes())
        data.setdefault('runtime',{})[vpath]=h.sha((b/relative).read_bytes())
finally:vol.close()
assert disk.name=='owned.img' and disk.resolve()!=h.disk(src).resolve()
esp=(dev/'esp.bin').read_bytes()
with disk.open('r+b') as f:
    f.seek(10240*512)
    assert f.read(3)==esp[:3]
    assert len(esp)<32*1024*1024
    f.seek(10240*512);f.write(esp)
    f.seek(10240*512);assert f.read(len(esp))==esp
    # Test fixture only. Pair each valid install record with the newly
    # compiled kernel ID. No system-install or upgrade claim.
    import zlib
    paired=0
    for sector in (41,42):
        f.seek(sector*512)
        r=bytearray(f.read(512))
        if r[:8]!=b'ENGINEI6':continue
        assert r[24:56]==orig['build'].encode() and zlib.crc32(r[:508])==int.from_bytes(r[508:],'little')
        r[24:56]=build.encode()
        r[508:]=zlib.crc32(r[:508]).to_bytes(4,'little')
        f.seek(sector*512);f.write(r)
        paired+=1
    assert paired
    data['development_record_count']=paired
def inspect():
    with disk.open('rb') as f:
        gen,tree=h.catalog(f)
        hashes={}
        for path,entry in tree.items():
            if entry[3]==1:
                b=h.read(f,entry)
                row=dict(size=len(b),sha256=h.sha(b))
                if path.startswith(docs) and len(b)<3000:row['hex']=b.hex()
                hashes[path]=row
        return dict(generation=gen,files=sorted(tree),hashes=hashes)
data['before']=inspect()
assert all(data['before']['hashes'][path]['sha256']==sha for path,sha in data['runtime'].items())
h.save(out/'staged.json',data)
def snapshot():
    g.qmp('stop')
    try:return inspect()
    finally:g.qmp('cont')
def act(label,trigger,args=''):
    start=len(g.log())
    trigger()
    if reject:
        for i in range(50):
            if 'M8_CPL3_CREATED' in g.log()[start:]:break
            time.sleep(.15)
    else:g.wait('M8_CPL3_CREATED',start,45)
    limit=time.monotonic()+240
    while (not reject or 'M8_CPL3_CREATED' in g.log()[start:]) and not re.search('M8_JOB_FAILED|M8_JOB_DONE',g.log()[start:]):
        if time.monotonic()>limit:raise TimeoutError(g.log()[-250:])
        if label=='run':
            for stage,va in re.findall(r'(?m)^P ([0-9a-f]{8}) ([0-9a-f]{8})',worker_output(g))[-1:]:
                if stage in data['memory']:continue
                addr=int(va,16)
                g.qmp('stop')
                try:
                    info=g.qmp('human-monitor-command',{'command-line':'info mem'})
                    matches=[]
                    for line in info.splitlines():
                        pair=re.match(r'^\s*([0-9a-f]+)-([0-9a-f]+)\s+',line)
                        if pair and int(pair[1],16)<addr+8192 and int(pair[2],16)>addr:matches.append(line.strip())
                    if matches:data.setdefault('rawMappingAttempts',{}).setdefault(stage,[]).append(matches)
                    if matches and all(re.search(r'\sur[w-]$',line) for line in matches):
                        data['memory'][stage]=matches
                        print(stage,matches,flush=True)
                finally:g.qmp('cont')
        time.sleep(.05)
    p.drain()
    shot(g,out,label)
    row=dict(boot=boot,start=start,end=len(g.log()),args=args,worker=worker_output(g),disk=snapshot())
    print(label,row['worker'][-550:],g.log()[start:][-460:],flush=True)
    row['app']=files.app(g)
    row['buttons']=[c[5] for c in files.controls(g) if 12000 <= c[5] < 12400]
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
    if reject and 12003 not in data['review-'+key]['buttons']:return False
    row=act('install-'+key,lambda:p.desktop(12003,True,settle=False))
    root=roots[key]
    if reject and root+'/product.bin' not in row['disk']['files']:return False
    assert root+'/product.bin' in row['disk']['files']
    for f,sha in cases[key]['files'].items():assert row['disk']['hashes'][root+'/'+f]['sha256']==sha
    return True
def select(key):
    front(g,p)
    p.desktop(12208,True)
    entries=files.entries(g)
    registered=sorted((r for r in roots.values() if r in entries),key=lambda path:entries[path]['index'])
    p.desktop(12200+registered.index(roots[key]),True)
def launch(key,label,args=''):
    select(key)
    p.desktop(12301,True)
    choose_file(g,p,roots[key]+'/pages.exe')
    return act(label,lambda:p.desktop(54011,True,settle=False))
data['memory']={}
for boot in (1,):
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
                if newapp('pages'):launch('pages','run')
            except BaseException:
                shot(g,out,'failure')
                raise
    finally:
        if vm.serial.exists():(out/(tag+'.log')).write_bytes(vm.log().encode())
        data[tag+'-end']=inspect()
        h.save(out/'observation.json',data)
    if reject:
        assert docs+'report.bin' not in data[tag+'-end']['files']
        continue
    report=bytes.fromhex(data[tag+'-end']['hashes'][docs+'report.bin']['hex'])
    (out/'report.bin').write_bytes(report)



