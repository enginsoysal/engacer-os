from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='894444158c3956dd8a28b6a3c730c3436244b633','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
names=['edge-cut.dat','edge-grow.dat','edge-empty.dat','edge-cycle.dat']
positions=[1+challenge[0]%90,4097+challenge[1],0,1+challenge[2]%90]
contents=[challenge[:positions[0]],challenge.ljust(positions[1],b'\0'),b'',challenge[:positions[3]].ljust(128,b'\0')]
def one(bits,raw,fresh):
    need(len(raw)==19712,'size')
    h=struct.unpack_from('<128I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,7,0,fresh,0,127) and h[56]==1,'headers '+str(h[:12]))
    need(h[60:64]==(1,)*4,'closes')
    if not fresh:need(h[57:60]==(128,1,128),'regrow '+str(h[57:60]))
    for i,pos in enumerate(positions):
        r=h[8+i*12:20+i*12]
        if not fresh:need(r[:8]==(1,pos,1,pos,pos,1,0,6),f'set and stale {i} {r}')
        need(r[8:]==(0,5,1,len(contents[i])),f'read only or size {i} {r}')
        body=raw[512+4800*i:5312+4800*i]
        need(body==contents[i].ljust(4800,b'\xcc'),f'data or guard {i} {body[:148]}')
    return pid
def metadata(disk,docs,index):
    targets={docs+n:value for n,value in zip(names,contents)}
    selected={p for p in disk['files'] if p.startswith(docs+'edge-')}
    need(selected==(set(targets) if index>=3 else set()),f'actual paths {index} {selected}')
    if index>=3:
        for name,value in targets.items():
            row=disk['hashes'][name]
            need(row['size']==len(value) and row['sha256']==sha(value) and bytes.fromhex(row['hex'])==value,'target file content')
def report(bits,raw,fresh):
    a=one(bits,raw,0)
    b=one(bits,fresh,1)
    need(a!=b,'PID reuse')
    return a,b
def validate(key):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    fixtures=read(key+'/fixtures.json')
    case=fixtures['eofprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/eofprobe.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-eofprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']
        metadata(disk,docs,index)
        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/eofprobe.exe']['sha256']==case['files']['eofprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-eofprobe','install-eofprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in range(64) if i!=1]+[512+4800*i+j for i in range(4) for j in (0,1,127,128,4095,4096,4799)]
    for spot in spots:
        altered=bytearray(raw)
        altered[spot]^=1
        try:report(bits,altered,fresh)
        except ValueError:pass
        else:raise ValueError('accepted changed byte '+str(spot))
    disk=x['run']['disk']
    fake={**disk,'files':disk['files']+[docs+'edge-extra.dat']}
    try:metadata(fake,docs,3)
    except ValueError:pass
    else:raise ValueError('accepted extra file')
    print(key,'extra path rejected')
    print(key,'processes',pids,'resize and readback',len(spots),'altered reports rejected, no 1117 indication')
for k in ['eof32','eof64']:validate(k)











