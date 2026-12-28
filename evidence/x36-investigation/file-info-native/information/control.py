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
assert name in ('inf32','inf64')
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
roots={k:'/Applications/Windows/'+cases[k]['product'] for k in ('infprobe',)}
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
    for key in ('infprobe',):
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
        import zlib
        banks=[]
        for bank in range(2):
            f.seek(512*2369536+4096*841*bank)
            head=f.read(4096)
            table=f.read(12288*280)
            if (head[:8]==b'ENGINEV6' and struct.unpack_from('<Q',head,24)[0]==gen and
                struct.unpack_from('<II',head,32)==(12288,zlib.crc32(table)) and
                struct.unpack_from('<I',head,4092)[0]==zlib.crc32(head[:4092])):
                banks.append((bank,table))
        _,table=max(banks)
        slots={rec[0].split(b'\0')[0].decode():i+1 for i,rec in enumerate(struct.iter_unpack('<256sQQII',table)) if rec[4]}
        for path,entry in tree.items():
            if entry[3]==1:
                b=h.read(f,entry)
                row=dict(size=len(b),sha256=h.sha(b))
                if (((path.startswith(docs) or "/.Engacer/Temp/" in path) and len(b)<65536) or (len(b)==552 and b[264:].split(bytes([0]))[0].startswith(docs.encode()))):row['hex']=b.hex()
                if path.startswith(docs+'record-'):
                    row['slot']=slots[path]
                    row['catalog']=table[280*(slots[path]-1):280*slots[path]].hex()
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
    g.wait('M8_CPL3_CREATED',start,45)
    limit=time.monotonic()+660
    while not re.search('M8_JOB_FAILED|M8_JOB_DONE',g.log()[start:]):
        if time.monotonic()>limit:raise TimeoutError(g.log()[-250:])
        time.sleep(.1)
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
    assert 12003 in data['review-'+key]['buttons']
    row=act('install-'+key,lambda:p.desktop(12003,True,settle=False))
    root=roots[key]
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
    choose_file(g,p,roots[key]+'/infprobe.exe')
    p.background_service=True
    return act(label,lambda:p.desktop(54011,True,settle=False))
for boot in (1,):
    tag='boot'+str(boot)
    trace=out.resolve()/'cpu-local-only.log'
    code=(inputs.parent/'headers.log').read_text()
    ip=sum(int(re.search(k+r': (0x[0-9A-Fa-f]+)',code)[1],16) for k in ('AddressOfEntryPoint','ImageBase'))
    vm=ui.guest(work/tag,disk,media='installed',ready='M7_DESKTOP_READY',ram=512,extra=['-cpu','max,x2apic=off,rdrand=on','-d','cpu','-dfilter',hex(ip)+'+1','-D',str(trace)])
    ui.s.normal_boot(vm)
    default=vm.wait
    vm.wait=lambda tag,*rest,**kw: default(tag,*rest,**kw) if rest or kw else default(tag,0,600)
    assert not any('.iso' in s.lower() or 'blkdebug' in s for s in vm.args)
    print(tag,flush=True)
    try:
        with vm as g:
            g.sock.settimeout(120)
            assert 'M7_DESKTOP_READY build='+build in g.log()
            data['cpus']=[{k:v for k,v in cpu.items() if k in ('cpu-index','qom-path','props','target')} for cpu in g.qmp('query-cpus-fast')]
            for cpu in data['cpus']:
                cpu['apic']=g.qmp('qom-get',{'path':cpu['qom-path'],'property':'apic-id'})
            print('Topology',data['cpus'],flush=True)
            p=ui.Pointer(g)

            c=desktop.c
            try:
                p.drain()
                data[tag+'-begin']=snapshot()
                if boot==1:
                    if newapp('infprobe'):
                        launch('infprobe','run')
                        p.background_service=False
                        launch('infprobe','fresh')
                else:launch('infprobe','reopened')
            except BaseException:
                shot(g,out,'failure')
                raise
    finally:
        if vm.serial.exists():(out/(tag+'.log')).write_bytes(vm.log().encode())
        data[tag+'-end']=inspect()
        h.save(out/'observation.json',data)
    record='report.bin' if boot==1 else 'cold.bin'
    report=bytes.fromhex(data[tag+'-end']['hashes'][docs+record]['hex'])
    (out/record).write_bytes(report)
    (out/'restart.bin').write_bytes(bytes.fromhex(data[tag+'-end']['hashes'][docs+'restart.bin']['hex']))



