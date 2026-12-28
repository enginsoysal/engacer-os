from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='3cda1de61336efeb50f93ae524aa9c157d8ee326','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==1024,'size')
    h=struct.unpack('<256I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,1,0,fresh,0,127) and h[56]==1,'headers '+str(h[:12]))
    need(raw[64:192]==challenge,'challenge')
    need(h[8:14]==(1,0,8,1,0,0),'lifetime '+str(h[8:14]))
    ref=read('host.json')['x86' if bits==32 else 'x64']
    need(ref['status']==0 and ref['stderr']=='' and list(h[64:170])==ref['observed'],'Windows mismatch '+str([(i,x,y) for i,(x,y) in enumerate(zip(h[64:170],ref['observed'])) if x!=y][:8]))
    v=h[64:170]
    need(v[:8]==(1,1,1,1,0,0x80020008,0x80020008,0),'exports and HRESULT')
    n=4 if bits==32 else 6
    need(v[10:10+n]==(0,)*n and v[20]==0xabab0000 and v[22]==0x8ac32f72,'init and clear')
    need(v[30]==0xababffff and v[40]==0x55550003,'invalid type preserves bytes')
    need(v[50]==0xabab0003 and v[52]==0x8ac32f72 and v[61]==0xabab0005 and v[63:65]==(0,0xc00c0000),'integer and double')
    need(v[59:69]==v[70:80] and v[69]==0,'self copy')
    need(v[80:97]==(0,8,1,1,0,1,0,0,5,0x2665,0,0x6587,0xd83d,0xde80,0,0,0),'embedded NUL and independence')
    need(v[97:]==(0,0x4008,1,0,0,5,0x6587,0,1),'BYREF')
    value=bytearray(challenge+b'\0\0')
    need(raw[844:974]==value,'deep copy')
    value[fresh+6]^=0x65
    need(raw[704:834]==value and h[14:16]==(0,0),'mutated source and clear')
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
    case=fixtures['vrrprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/vrrprobe.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-vrrprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/vrrprobe.exe']['sha256']==case['files']['vrrprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-vrrprobe','install-vrrprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in [0,*range(2,16),16,56,*range(64,170)]]+[*range(704,834),*range(844,974)]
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
    print(key,'processes',pids,'VARIANT',len(spots),'altered reports rejected, no 1117 indication')
for k in ['vrr32','vrr64']:
    validate(k)

