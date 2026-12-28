from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='03802fb7228a988d63283e711766956538a21f4e','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
temp='C:\\Users\\Owner\\AppData\\Temp\\'
def one(bits,raw,fresh):
    need(len(raw)==3072,'size')
    h=struct.unpack_from('<128I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,3,0,fresh,0,127),'headers '+str(h[:12]))
    need(h[56]==1 and h[8:24]==(0,87,0,87,len(temp),len(temp),1-fresh,1-fresh,1,1,1,80,1,80,0,998),'file I/O or output errors '+str(h[:24]))
    need(raw[256:320]==challenge[:64],'cross-open readback')
    for i in range(10):
        wide=i%2
        data=temp.encode('utf-16-le' if wide else 'utf8')
        n=len(data)//(wide+1)
        cap=[104,0,5,n,n+1][i//2]
        r=raw[512+i*256:768+i*256]
        need(struct.unpack_from('<3I',r)==(cap,wide,n+int(cap<=n)),f'index {i} wanted {cap,wide,n} got {r[:110]!r}')
        value=b'' if cap<=n else data+bytes(wide+1)
        need(r[12:]==b'\xcc'*4+value+b'\xcc'*(240-len(value)),f'guard or name {i}: {r[:110]!r}')
    return pid
def metadata(disk,target,index):
    root=target+'/.Engacer/Temp/'+sha(b'/Users/Owner')[:32]
    suffix=challenge[:8].hex()
    targets={root+f'/t{i}-'+suffix:challenge[32*i:32*i+32] for i in (0,1)}
    selected={p for p in disk['files'] if suffix in p}
    need(selected==(set(targets) if index>=3 else set()),f'actual paths {index} {selected} vs {targets.keys()}')
    if index>=3:
        for name,value in targets.items():
            row=disk['hashes'][name]
            need(row['sha256']==sha(value) and bytes.fromhex(row['hex'])==value,'target file content')
def report(bits,raw,fresh):
    a=one(bits,raw,0)
    b=one(bits,fresh,1)
    need(a!=b,'PID reuse')
    return a,b
def validate(key):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    fixtures=read(key+'/fixtures.json')
    case=fixtures['tmpprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/tmpprobe.msi'
    target='/Applications/Windows/'+case['product']
    path=docs+'report.bin'
    log=(w/key/'boot1.log').read_text()
    need(x['build']==stamp['build'] and 'ENGINE_OS_KERNEL_ENTRY build='+stamp['build'] in log,'build')
    need(x['runtime']==stamp['runtime'] and len(x['runtime'])==3,'runtime')
    need(x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk'],'clone')
    need(not re.search(r'M8_JOB_FAILED|M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',log,re.I),'guest health')
    need(case['arch']==('Intel;1033' if bits==32 else 'x64;1033'),'installer architecture')
    need(target not in x['before']['files'],'clean')
    need(sha(challenge)==fixtures['challenge'],'seed')
    raw=(w/key/'report.bin').read_bytes()
    fresh=(w/key/'restart.bin').read_bytes()
    pids=report(bits,raw,fresh)
    actual={}
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-tmpprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']
        metadata(disk,target,index)
        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/tmpprobe.exe']['sha256']==case['files']['tmpprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-tmpprobe','install-tmpprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in [0,2,3,4,5,6,7,*range(8,24),56,64,72]]+[512+256*i+j for i in range(10) for j in (0,8,12,16,255)]
    for spot in spots:
        altered=bytearray(raw)
        altered[spot]^=1
        try:report(bits,altered,fresh)
        except ValueError:pass
        else:raise ValueError('accepted changed byte '+str(spot))
    disk=x['run']['disk']
    fake={**disk,'files':disk['files']+['/Users/Owner/AppData/Temp/t0-'+challenge[:8].hex()]}
    try:metadata(fake,target,3)
    except ValueError:pass
    else:raise ValueError('accepted extra file')
    print(key,'extra path rejected')
    print(key,'processes',pids,'temp paths',len(spots),'altered reports rejected, no 1117 indication')
for k in ['tmp32','tmp64']:validate(k)









