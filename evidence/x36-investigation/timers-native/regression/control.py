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
assert name in ('dlg32','dlg64')
inputs=Path(sys.argv[1])
src=Path(sys.argv[2])
out=Path(__file__).parent/name/'result'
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
roots={k:'/Applications/Windows/'+cases[k]['product'] for k in ('dlgqa',)}
data=dict(build=build,baseline_iso=iso,proof=proof)
with disk.open('rb') as f:
    _,tree=h.catalog(f)
    clean(tree)
    assert sorted(tree)==orig['files']
import fixture1,shutil
scratch=out/'independent'/'fixture'
if not scratch.exists():
    shutil.copytree('include',scratch/'include')
    shutil.copytree('kernel/storage',scratch/'kernel/storage')
fixture1.ROOT=scratch
import ctypes
assert fixture1.types.Volume.rights36.size == 6144
vol=h.StoppedDisk(disk,h.library())
try:
    for key in ('dlgqa',):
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
def require(value,detail):
    if not value:
        raise ValueError(detail)

def rights_catalog(stream):
    stream.seek(1024+4*128+32)
    start,last=struct.unpack('<QQ',stream.read(16))
    require(start==2369536 and start<last<stream.seek(0,2)//512,'partition')
    blocks=(last-start+1)//8
    banks=[]
    for bank in range(2):
        stream.seek(512*start+4096*841*bank)
        h=stream.read(4096)
        table=stream.read(12288*280)
        if (h[:8]==b'ENGINEV6' and struct.unpack_from('<IIQ',h,8) in ((3,280,blocks),(4,280,blocks))
                and struct.unpack_from('<II',h,32)==(12288,zlib.crc32(table))
                and struct.unpack_from('<I',h,4092)[0]==zlib.crc32(h[:4092])):
            banks.append((struct.unpack_from('<Q',h,24)[0],bank,table,h))
    require(banks,'no valid catalog')
    generation,bank,table,h=max(banks)
    restrictions={}
    ver=struct.unpack_from('<I',h,8)[0]
    require(ver==3 or h[40:48]==b'EGRW0001','permissions marker')
    records={}
    for index,(path,first,n,crc,kind) in enumerate(struct.iter_unpack('<256sQQII',table)):
        code=(h[64+index//4]>>(index%4*2))&3
        if code:
            require(ver==4 and kind==1,'unsupported file restriction')
            restrictions[path.split(b'\0')[0].decode()]=code
        if not kind:continue
        name=path.split(b'\0')[0].decode()
        require(kind in (1,2) and name not in records,name)
        if n:require(1696<=first<blocks and n<=(blocks-first)*4096,name)
        records[name]=(512*start+4096*first,n,crc,kind)
    return generation,records,restrictions


def inspect():
    with disk.open('rb') as f:
        gen,tree,denied=rights_catalog(f)
        hashes={}
        for path,entry in tree.items():
            if entry[3]==1:
                b=h.read(f,entry)
                row=dict(size=len(b),sha256=h.sha(b))
                if (((path.startswith(docs) or "/.Engacer/Temp/" in path) and len(b)<65536) or (len(b)==552 and b[264:].split(bytes([0]))[0].startswith(docs.encode()))):row['hex']=b.hex()
                hashes[path]=row
        return dict(generation=gen,denied=denied,files=sorted(tree),hashes=hashes)
data['before']=inspect()
assert all(data['before']['hashes'][path]['sha256']==sha for path,sha in data['runtime'].items())
h.save(out/'staged.json',data)
def snapshot():
    g.qmp('stop')
    try:return inspect()
    finally:g.qmp('cont')
home=Path(__file__).parent
import json
def dialogs():
    address,capacity=ui.symbol('ui_windows144',installed=True)
    windows=[]; owner_enabled=None
    for ptr in struct.unpack('<'+str(capacity//8)+'Q',ui.memory(g,address,capacity)):
        if not ptr:continue
        row=ui.memory(g,ptr,440)
        handle,parent,owner=struct.unpack_from('<3Q',row)
        x,y,width,height,style,ex,shown,enabled=struct.unpack_from('<4i4I',row,24)
        if parent or not shown:continue
        kind=row[312:440].decode('utf-16-le','replace').split('\0')[0]
        if kind.lower()=='msctls_progress32':owner_enabled=enabled
        if kind!='#32770':continue
        windows.append(dict(handle=handle,area=[x,y,width,height],class_name=kind,title=row[56:312].decode('utf-16-le','replace').split('\0')[0]))
    for item in windows:item['owner_enabled']=owner_enabled
    return windows
def act(label,trigger,args=''):
    start=len(g.log())
    trigger()
    g.wait('M8_CPL3_CREATED',start,45)
    sequence=[]; history=[]; actions=[]; waiting=None; open_time=0; observed=None
    limit=time.monotonic()+(160 if label in ('run','fresh') else 660)
    while not re.search('M8_JOB_FAILED|M8_JOB_DONE',g.log()[start:]):
        if time.monotonic()>limit:raise TimeoutError(g.log()[-250:])
        if label in ('run','fresh'):
            from PIL import Image
            ppm=out/'last-capture.ppm'
            def read_symbol(n):
                address,size=ui.symbol(n,installed=True)
                return int.from_bytes(ui.memory(g,address,size),'little')
            def status():
                return dict(paints=read_symbol('paints'),revision=read_symbol('ui_revision144'),synced=read_symbol('foreign_sync144.last_revision'),windows=dialogs())
            g.qmp('stop')
            try:
                first=status()
                g.qmp('screendump',{'filename':str(ppm)})
                again=status()
            finally:g.qmp('cont')
            if first!=again:raise ValueError('table changed while paused')
            boxes=first['windows']
            if len(boxes)>1:raise ValueError(boxes)
            current=boxes[0] if boxes else None
            raw=hashlib.sha256(ppm.read_bytes()).hexdigest()
            frame=out/(label+'-sample-'+str(len(history)).zfill(3)+'.png')
            with Image.open(ppm) as image:image.save(frame)
            eligible=first['revision']==first['synced'] and (not sequence or current==sequence[-1]['modal'] or first['paints']>sequence[-1]['paints'])
            history.append(dict(first,after=again,eligible=eligible,name=frame.name,raw=raw,sha256=hashlib.sha256(frame.read_bytes()).hexdigest()))
            if len(history)>190:raise TimeoutError('too many samples')
            if not eligible:
                if waiting is not None or current!=observed:print('pending render',first,flush=True)
                time.sleep(.045)
                continue
            if current!=observed:
                print(label,'visible modal',current,flush=True)
                observed=current;open_time=time.monotonic()
            selected=out/(label+'-qmp-'+str(len(sequence)).zfill(3)+'.png')
            selected.write_bytes(frame.read_bytes())
            sequence.append(dict(name=selected.name,raw=raw,modal=current,sha256=history[-1]['sha256'],paints=first['paints'],sample=len(history)-1))
            if len(sequence)>150:raise TimeoutError('too many distinct frames')
            if waiting and not current:
                actions[-1]['after']=len(sequence)-1
                waiting=None
            elif current and current['owner_enabled']==0 and not waiting and time.monotonic()-open_time>=1.15:
                left,top,width,height=current['area']
                with Image.open(ppm) as cap:
                    ink=cap.convert('L').crop((left+5,top+42,left+width-6,top+height//2))
                    if ink.getextrema()[1]-ink.getextrema()[0]<48:
                        time.sleep(.2)
                        continue
                key=['ret','esc'][len(actions)]
                reply=g.qmp('send-key',{'keys':[{'type':'qcode','data':key}],'hold-time':80})
                waiting=current
                actions.append(dict(key=key,before=len(sequence)-1,reply=reply))
                print(label,'key',actions[-1],flush=True)
            time.sleep(.35)
        else:time.sleep(.1)
    p.drain()
    shot(g,out,label)
    row=dict(boot=boot,start=start,end=len(g.log()),args=args,worker=worker_output(g),disk=snapshot())
    print(label,row['worker'][-550:],g.log()[start:][-460:],flush=True)
    row['frames']=sequence;row['actions']=actions;row['history']=history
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
    choose_file(g,p,roots[key]+'/dlgqa.exe')
    p.background_service=True
    return act(label,lambda:p.desktop(54011,True,settle=False))
for boot in (1,):
    tag='boot'+str(boot)
    trace=out.resolve()/'cpu-local-only.log'
    code=(inputs.parent/'headers.log').read_text()
    ip=sum(int(re.search(k+r': (0x[0-9A-Fa-f]+)',code)[1],16) for k in ('AddressOfEntryPoint','ImageBase'))
    callback=int(re.search(r'ImageBase: (0x[0-9A-Fa-f]+)',code)[1],16)+int(re.search(r'Name: \S*on_message\S*\s+RVA: (0x[0-9A-Fa-f]+)',code)[1],16)
    filters=[ip,callback]
    if name=='dlg32':
        from exports_check import scan,checked
        data["controls"]=scan(b)
        filters.extend(checked(data["controls"]))
    vm=ui.guest(work/tag,disk,media='installed',ready='M7_DESKTOP_READY',ram=512,extra=['-cpu','max,x2apic=off,rdrand=on','-d','cpu','-dfilter',','.join(hex(t)+'+1' for t in filters),'-D',str(trace)])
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
                    if newapp('dlgqa'):
                        launch('dlgqa','run')
                        p.background_service=False
                        launch('dlgqa','fresh')
                else:launch('dlgqa','reopened')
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
