from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='d4e4ed507cf29714a8acf4e26eff0d1c82791e2c','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
from functools import lru_cache
STEP=(1<<18)-17
@lru_cache(maxsize=4)
def expected(bits,fresh):
    total=((70 if bits==32 else 10)<<20)+123
    pos=[0,(8<<20)-58,((64<<20)-58) if bits==32 else STEP-20,total-128]
    samples=[bytearray() for _ in pos]
    h=hashlib.sha256()
    for j,start in enumerate(range(0,total,STEP)):
        b=bytearray((challenge*2048)[:min(STEP,total-start)])
        marker=struct.unpack_from('<I',challenge,4*(j%32))[0]^(((j+1)*0x9e3779b9)&0xffffffff)
        struct.pack_into('<I',b,0,marker)
        if fresh:
            for patch in (8<<20,64<<20):
                for i in range(max(start,patch-53),min(start+len(b),patch+66)):
                    b[i-start]=challenge[1+i-(patch-53)]
        h.update(b)
        for k,offset in enumerate(pos):
            lo=max(offset,start);hi=min(offset+128,start+len(b))
            if hi>lo:samples[k]+=b[lo-start:hi-start]
    return total,h.hexdigest(),b''.join(samples)
def one(bits,raw,fresh):
    need(len(raw)==1024,'size')
    h=struct.unpack('<256I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,1,0,fresh,0,127) and h[56]==1,'headers '+str(h[:12]))
    need(raw[64:192]==challenge,'challenge')
    length,digest,samples=expected(bits,fresh)
    chunks=(2 if bits==32 else 1) if fresh else (length+STEP-1)//STEP
    need(h[8:16]==(1,length if fresh else 0,chunks,119*chunks if fresh else length,length,1,1,0),'write '+str(h[8:16]))
    need(h[48:54]==(length,0,5,0,4,1),'reopen and denied write '+str(h[48:54]))
    need(raw[256:768]==samples,'independent sample comparison')
    return pid
def cpu(key,x):
    bits=int(key[-2:])
    cpus=x['cpus']
    need(sorted((v['cpu-index'],v['apic']) for v in cpus)==[(0,0),(1,1)],'vCPU topology')
    code=(w/Path(key).name/'headers.log').read_text()
    ip=sum(int(re.search(k+r': (0x[0-9A-Fa-f]+)',code)[1],16) for k in ('AddressOfEntryPoint','ImageBase'))
    rows=read(key+'/cpu.json')['records']
    need(len(rows)>=2 and all(r['cpl']==3 and int(r['ip'],16)==ip and 'DPL=3 CS'+str(bits) in r['cs'] for r in rows),'guest entry mode '+str(rows))
def report(bits,raw,fresh):
    a=one(bits,raw,0)
    b=one(bits,fresh,1)
    need(a!=b,'PID reuse')
    return a,b
def validate(key):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    fixtures=read(Path(key).name+'/fixtures.json')
    case=fixtures['exqprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/exqprobe.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-exqprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']
        large=hashes.get(docs+'spill.bin')
        need((large is not None)==(index>=3),'file timing')
        if large is not None:
            length,digest,_=expected(bits,int(index>=4))
            need(large['size']==length and large['sha256']==digest,'independent disk digest '+str(index))
            if index in (3,4):print(key,index,length,digest)


        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/exqprobe.exe']['sha256']==case['files']['exqprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-exqprobe','install-exqprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in [0,*range(2,16),16,56,*range(48,54),*range(64,192)]]
    for spot in spots:
        altered=bytearray(raw)
        altered[spot]^=1
        try:report(bits,altered,fresh)
        except ValueError:pass
        else:raise ValueError('accepted changed byte '+str(spot))
    cpu(key,x)
    import copy
    fake=copy.deepcopy(x)
    fake['cpus'][0]['apic']=1
    try:cpu(key,fake)
    except ValueError:pass
    else:raise ValueError('accepted false APIC')
    print(key,'false topology rejected')
    print(key,'processes',pids,'file persistence',len(spots),'altered reports rejected, no 1117 indication')
for k in ['xtq32','xtq64']:
    validate(k)
    original=read
    def read(n):
        r=original(n)
        if n==k+'/observation.json':
            r['boot1-end']['hashes']['/Users/Owner/Documents/spill.bin']['sha256']='0'*64
        return r
    try:validate(k)
    except ValueError as ex:
        if str(ex)!='independent disk digest 5':raise
        print(k,'changed disk digest rejected')
    else:raise ValueError('bad disk digest accepted')
    finally:read=original


