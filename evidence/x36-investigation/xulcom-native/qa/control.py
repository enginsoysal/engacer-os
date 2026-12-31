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
assert name in ('vri32','vri64')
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
roots={k:'/Applications/Windows/'+cases[k]['product'] for k in ('vriqa',)}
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
    for key in ('vriqa',):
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
                if path in [docs+'challenge.bin',docs+'report.bin',docs+'restart.bin'] and len(b)<65536:row['hex']=b.hex()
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
def act(label,trigger,args=''):
    start=len(g.log())
    host_start=time.perf_counter_ns()
    trigger()
    g.wait('M8_CPL3_CREATED',start,45)
    sequence=[]
    limit=time.monotonic()+660
    while not re.search('M8_JOB_FAILED|M8_JOB_DONE',g.log()[start:]):
        if time.monotonic()>limit:raise TimeoutError(g.log()[-250:])
        if label in ('run','fresh'):
            from PIL import Image
            ppm=out/'last-capture.ppm'
            g.qmp('screendump',{'filename':str(ppm)})
            raw=hashlib.sha256(ppm.read_bytes()).hexdigest()
            if not sequence or sequence[-1]['raw']!=raw:
                frame=out/(label+'-qmp-'+str(len(sequence)).zfill(3)+'.png')
                with Image.open(ppm) as image:image.save(frame)
                sequence.append(dict(name=frame.name,raw=raw,sha256=hashlib.sha256(frame.read_bytes()).hexdigest()))
            if len(sequence)>150:raise TimeoutError('too many distinct frames')
            time.sleep(.35)
        else:time.sleep(.1)
    p.drain()
    shot(g,out,label)
    row=dict(host_nanoseconds=time.perf_counter_ns()-host_start,boot=boot,start=start,end=len(g.log()),args=args,worker=worker_output(g),disk=snapshot())
    print(label,row['worker'][-550:],g.log()[start:][-460:],flush=True)
    row['frames']=sequence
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
    choose_file(g,p,roots[key]+'/'+args+'.exe')
    p.background_service=True
    return act(label,lambda:p.desktop(54011,True,settle=False))
for boot in (1,):
    tag='boot'+str(boot)
    trace=out.resolve()/'cpu-local-only.log'
    code=(inputs.parent/'headers.log').read_text()
    ip=sum(int(re.search(k+r': (0x[0-9A-Fa-f]+)',code)[1],16) for k in ('AddressOfEntryPoint','ImageBase'))
    filters=[ip]
    if name=='vri32':
        from exports_check import scan,checked
        data["controls"]=scan(b)
        filters.extend(checked(data["controls"]))
    import socket,threading
    server=socket.socket()
    server.bind(('127.0.0.1',0))
    server.listen(1)
    server.settimeout(180)
    port=server.getsockname()[1]
    uart=data['uart']=dict(device='isa-serial,index=1,iobase=0x2f8,irq=3,chardev=qacom')
    ready=threading.Event()
    def uart_io():
        with server:
            conn,_=server.accept()
            with conn:
                import select
                conn.settimeout(180)
                pre=b''
                while not ready.is_set():
                    if select.select([conn],[],[],0.1)[0]:
                        data=conn.recv(1024)
                        if not data:return
                        pre+=data
                uart['before']=dict(size=len(pre),sha256=hashlib.sha256(pre).hexdigest())
                uart['start_ns']=time.perf_counter_ns()
                buf=b''
                while len(buf)<12:
                    part=conn.recv(12-len(buf))
                    if not part:break
                    buf+=part
                    uart['out']=buf.hex()
                if buf==challenge[:12]:
                    uart['complete_ns']=time.perf_counter_ns()
                    conn.sendall(challenge[39:51])
                    uart['sent_ns']=time.perf_counter_ns()
                    uart['in']=challenge[39:51].hex()
                    try:
                        tail=conn.recv(1)
                        uart['termination']='close' if not tail else 'extra'
                    except ConnectionResetError:
                        tail=b''
                        uart['termination']='reset'
                    uart['closed_ns']=time.perf_counter_ns()
                    if tail:uart['out']+=tail.hex()
                    else:uart['eof']=True
    io=threading.Thread(target=uart_io,daemon=True)
    io.start()
    vm=ui.guest(work/tag,disk,media='installed',ready='M7_DESKTOP_READY',ram=512,extra=['-chardev',f'socket,id=qacom,host=127.0.0.1,port={port},server=off','-device',uart['device'],'-cpu','max,x2apic=off,rdrand=on','-d','cpu','-dfilter',','.join(hex(t)+'+1' for t in filters),'-D',str(trace)])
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
            ready.set()
            p=ui.Pointer(g)

            c=desktop.c
            try:
                p.drain()
                data[tag+'-begin']=snapshot()
                if boot==1:
                    if newapp('vriqa'):
                        launch('vriqa','run','vriqa')
                        p.background_service=False
                else:launch('vriqa','reopened')
            except BaseException:
                shot(g,out,'failure')
                raise
    finally:
        io.join(2)
        if vm.serial.exists():(out/(tag+'.log')).write_bytes(vm.log().encode())
        data[tag+'-end']=inspect()
        h.save(out/'observation.json',data)
