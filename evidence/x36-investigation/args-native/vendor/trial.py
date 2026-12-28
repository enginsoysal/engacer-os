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
msi=Path(sys.argv[1]).resolve()
expected=sys.argv[2]
name=sys.argv[3]
assert re.fullmatch('[a-z0-9-]+',name)

src=Path(sys.argv[4])
out=dev/name
out.mkdir()
desktop.c.OUT=out
orig=h.load(src/'base.json')
work,disk,proof=h.copy_sparse(h.disk(src),'x367browser')
assert disk.resolve()!=h.disk(src).resolve()
assert proof['source_sha256']==proof['clone_sha256']==orig['disk']
(out/'disk').write_text(str(disk))
blob=msi.read_bytes()
assert h.sha(blob)==expected
ref=h.load(w/'reference.json')['seal'+name[3:]]
assert expected==ref['msi']
with tempfile.TemporaryDirectory() as tmp:
    subprocess.run(['C:/Program Files/7-Zip/7z.exe','x','-y',msi,'Binary.WrappedExe','-o'+tmp],stdout=subprocess.DEVNULL,check=True)
    helper=(Path(tmp)/'Binary.WrappedExe').read_bytes()
    assert h.sha(helper)==ref['stream']
filename=ref['filename']
down='/Users/Owner/Downloads'
target=down+'/'+filename
data=dict(build=build,baseline_iso=iso,proof=proof,sha256=expected,bytes=len(blob),target=target)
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
    vol.put(target,blob)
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
        assert h.read(f,tree[target])==blob
        hashes={}
        for path,entry in tree.items():
            if entry[3]!=1:continue
            b=h.read(f,entry)
            info=dict(size=len(b),sha256=h.sha(b))
            if '/InstallerStage/' in path:info['exactPayload']=b==helper
            if '/InstallGenerations/' in path:info['generation']=int.from_bytes(b,'little')
            hashes[path]=info
        return dict(generation=gen,files=sorted(tree),hashes=hashes,msi=hashes[target]['sha256'])
def observe(label):
    p.drain()
    shot(g,out,label)
    row=dict(app=files.app(g),buttons=[c[5] for c in files.controls(g) if 12000 <= c[5] < 12400])
    g.qmp('stop')
    try:
        row['disk']=inspect()

    finally:g.qmp('cont')
    data[label]=row
    print(label,row['app'],row['buttons'],flush=True)
    h.save(out/'observation.json',data)
    return row
def monitor(g,p,out):
    info=dict(command=12017,samples=[],checks=0)
    data['attempt']=info
    start=len(g.log())
    info['serialOffset']=start
    info['prefixEnd']=g.log()[:start][-128:]
    # Dispatch with ordinary pointer edges, without waiting for CPU idle before sampling.
    for _attempt in range(120):
        visible=[c for c in files.controls(g) if c[5]==12017]
        if visible:break
        time.sleep(.05)
    info['controlPolls']=_attempt+1
    (x,y,width,height,_,action),=visible
    scale=ui.integer(g,'scale73',True)
    p.move((x+width//2)*scale//2,(y+height//2)*scale//2)
    p.drain()
    info['control']=[x,y,width,height,action]
    p.down(True)
    time.sleep(.045)
    p.down(False)
    print('Run staged helper requested',flush=True)
    limit=time.monotonic()+1680
    def hmp(command):
        return g.qmp('human-monitor-command',{'command-line':command})
    def sample():
        regs=hmp('info registers')
        info['checks']+=1
        if not re.search(r'CS\s*=\s*003b\b',regs,re.I):return
        g.qmp('stop')
        try:
            current=hmp('info registers')
            def fields(text):
                return [l.strip() for l in text.splitlines() if re.search(r'(^|\s)([RE]IP=|CS\s*=|CR3=)',l)]
            row={'running':fields(regs),'paused':fields(current)}
            row['sealLines']=g.log()[start:].count('PE32_SEAL36')
            if re.search(r'CS\s*=\s*003b\b',current,re.I):
                matches=[]
                base=ref['base']
                for line in hmp('info mem').splitlines():
                    pair=re.match(r'^\s*([0-9a-f]+)-([0-9a-f]+)\s+',line)
                    if pair and int(pair[1],16)<base+ref['image'] and int(pair[2],16)>base:matches.append(line.strip())
                row['memory']=matches
                row['tlb']=[line.strip() for line in hmp('info tlb').splitlines() if (m:=re.match(r'^\s*([0-9a-f]{8,16}):',line)) and base<=int(m[1],16)<base+ref['image']]
            info['samples'].append(row)
        finally:g.qmp('cont')
    stop=time.monotonic()
    while time.monotonic()<limit:
        segment=g.log()[start:]
        if re.search(r'M8_JOB_DONE|M8_JOB_FAILED|KERNEL_PANIC|M8_PROCESS_FAULT|W8_TASK_EXIT',segment):
            info['status']='terminal marker'
            break
        if ('PE32_READY' in segment or 'PE32_APP' in segment or 'PE32_SEAL36' in segment) and len(info['samples'])<12 and info['checks']<4000:
            sample()
            if info['checks']%150==0:time.sleep(.02)
        elif time.monotonic()-stop>16 and not segment.strip():
            if any(s in files.app(g)['notice'] for s in ['Cannot start this installer','Storage error','Insufficient space','Installer changed']):
                info['status']='preflight refusal'
                break
            time.sleep(.075)
        else:time.sleep(.002 if 'PE32_MAP' in segment or 'M8_CPL3_CREATED' in segment else .015)
    else:info['status']='time limit'
    h.save(out/'observation.json',data)
    time.sleep(2)
    print(info['status'],info['checks'],len(info['samples']),g.log()[start:][-760:],flush=True)
    info['worker']=worker_output(g)
    h.save(out/'observation.json',data)
    if info['status']=='time limit':p.background_service=True
    row=observe('post')
    h.save(out/'observation.json',data)
    if 12016 in row['buttons'] and info['status']!='time limit':
        p.desktop(12016,True)
        observe('cleanup')


data['before']=inspect()
assert all(data['before']['hashes'][path]['sha256']==sha for path,sha in data['runtime'].items())
h.save(out/'staged.json',data)
traces=','.join(hex(ip)+'+1' for ip in [ref['base']+ref['entry']])
data['filter']=traces
trace=out.resolve()/'cpu-local-only.log'
vm=ui.guest(work/name,disk,media='installed',ready='M7_DESKTOP_READY',ram=512,extra=['-cpu','max,x2apic=off,rdrand=on','-d','cpu','-dfilter',traces,'-D',str(trace)])
ui.s.normal_boot(vm)
wait_default=vm.wait
vm.wait=lambda tag,*rest,**kwargs: wait_default(tag,*rest,**kwargs) if rest or kwargs else wait_default(tag,0,960)
assert not any('.iso' in s.lower() or 'blkdebug' in s for s in vm.args)
print('Boot',name,flush=True)
try:
    with vm as g:
        g.sock.settimeout(140)
        assert 'M7_DESKTOP_READY build='+build in g.log()
        class PatientPointer(ui.Pointer):
            def drain(self):
                for i in range(10):
                    try:return super().drain()
                    except TimeoutError as e:
                        if i==9 or 'previous pointer edge' not in str(e):raise
                        print(name,'waiting for write',i+1,flush=True)
        p=PatientPointer(g)
        p.drain()
        desktop.c.key(g,'esc')
        desktop.close_all(g,p)
        desktop.launch(g,p,'files',1)
        files.visit(g,p,down)
        row=files.item(g,p,filename)
        shot(g,out,'downloads')
        start=len(g.log())
        files.double(g,p,row)
        print('Opened',name,flush=True)
        g.wait('M8_CPL3_CREATED',start,360)
        limit=time.monotonic()+1680
        while not re.search('M8_JOB_FAILED|M8_JOB_DONE',g.log()[start:]):
            if time.monotonic()>limit:raise TimeoutError(g.log()[-250:])
            time.sleep(.25)
        p.drain()
        data['buttons']=[c[5] for c in files.controls(g) if 12000 <= c[5] < 12400]
        data['app']=files.app(g)
        data['worker']=worker_output(g)
        print(data['app'],data['worker'][-330:],flush=True)
        review=observe('review')
        if 12015 in review['buttons']:
            assert 12015 in review['buttons'] and 12017 not in review['buttons'] and 12003 not in review['buttons']
            p.desktop(12015,True)
            staged=observe('stage')
            assert 12016 in staged['buttons']
            assert 12003 not in staged['buttons']
            assert sum(x.get('exactPayload',False) for x in staged['disk']['hashes'].values())==1
            if 12017 in staged['buttons']:
                monitor(g,p,out)
            else:
                p.desktop(12016,True)
                observe('cleanup')
        data['installed']=[k for k in files.entries(g) if k.lower().startswith('/applications/windows/')]
finally:
    if vm.serial.exists():(out/'guest.log').write_bytes(vm.serial.read_bytes())
data['after']=inspect()
data['added']=sorted(set(data['after']['files'])-set(data['before']['files']))
data['removed']=sorted(set(data['before']['files'])-set(data['after']['files']))
print(data['added'],data['removed'])
h.save(out/'observation.json',data)


print('Registered items',data['installed'])
assert not re.search(r'(?<!\d)1117(?!\d)|0x0+45d\b', (out/'guest.log').read_text(),re.I)
