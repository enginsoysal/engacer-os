from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='135c03ef812ae6c9661235ee63dc45f3a28d7491','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
variant='off'
def one(bits,raw,fresh):
    need(len(raw)==384,'size')
    h=struct.unpack_from('<96I',raw)
    pid=h[1]
    need(pid,'process')
    exp=[bits,pid,fresh,1,127,1,0,0]
    need(h[8]>=1 and h[16]>=0x80000001,'required CPUID leaves')
    exp+=h[8:24]
    def api(n):
        spec={2:(15,8),3:(15,23),6:(15,25),8:(15,4),9:(15,6),10:(15,26),12:(23,20),13:(14,0),14:(14,13),36:(14,9),37:(14,19),38:(14,20)}
        if n not in spec:return 0
        word,bit=spec[n]
        return (h[word]>>bit)&1
    need([api(n) for n in (13,36,37,38)]==[1,1,1,int(variant=='on')],'guest CPUID feature selection')
    exp.extend(api(n) for n in range(48))
    exp.extend(api((challenge[j+20*fresh]+fresh)%48) for j in range(20))
    exp+=[0,0,api(38),0]
    need(len(exp)==len(h),'coverage')
    wrong=[(i,e,x) for i,(e,x) in enumerate(zip(exp,h)) if e!=x]
    need(not wrong,f'{bits} second={fresh} field expected actual {wrong[:24]}')
    return pid
def cpu(key,x):
    bits=int(key[-2:])
    cpus=x['cpus']
    need(sorted((v['cpu-index'],v['apic']) for v in cpus)==[(0,0),(1,1)],'vCPU topology')
    code=(w/Path(key).name/'headers.log').read_text()
    ip=sum(int(re.search(k+r': (0x[0-9A-Fa-f]+)',code)[1],16) for k in ('AddressOfEntryPoint','ImageBase'))
    rows=read(key+'/cpu.json')['records']
    want={ip}
    if bits==32:
        blob=x['controls']
        from exports_check import checked
        want.update(checked(blob))
    need(all(r['cpl']==3 and int(r['ip'],16) in want and 'DPL=3 CS'+str(bits) in r['cs'] for r in rows),'guest entry mode')
    visits={hex(v):sum(int(r['ip'],16)==v for r in rows) for v in want}
    need(min(visits.values())>=2,'missing user-mode entry '+repr(visits))
    print(key,'CPL3 entry samples',visits)
def report(bits,raw,fresh):
    a=one(bits,raw,0)
    b=one(bits,fresh,1)
    need(a!=b,'PID reuse')
    return a,b
def validate(key):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    fixtures=read(Path(key).name+'/fixtures.json')
    case=fixtures['pffqa']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/pffqa.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-pffqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/pffqa.exe']['sha256']==case['files']['pffqa.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-pffqa','install-pffqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    imports=(w/key/'headers.log').read_text()
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and 'Symbol: InitCommonControls (' not in imports,'ordinal-only import')
    total=0
    for other,src in ((False,raw),(True,fresh)):
        for i in set(range(8))-{1}|set(range(24,96)):
            altered=bytearray(src)
            altered[4*i]^=1
            try:report(bits,raw,altered) if other else report(bits,altered,fresh)
            except ValueError:total+=1
            else:raise ValueError('accepted changed field '+str(i))
    cpu(key,x)
    need(x['cpu_model']=='max,x2apic=off,rdrand=on,sse4.2='+variant,'model')
    for core in x['cpus']:
        need(core['cpuid_features']=={'sse3':True,'ssse3':True,'sse4.1':True,'sse4.2':variant=='on'},'QMP core properties')
    for word,bit in [(14,20),(14,13),(15,26),(23,20)]:
        mutant=bytearray(raw)
        mutant[4*word+bit//8]^=1<<(bit%8)
        try:report(bits,mutant,fresh)
        except ValueError:pass
        else:raise ValueError('accepted false CPUID sample')
    print(key,'SSE4.2',variant,'CPUID(1).ECX',hex(struct.unpack_from('<I',raw,14*4)[0]),'PF38',struct.unpack_from('<I',raw,62*4)[0])
    import copy
    fake=copy.deepcopy(x)
    fake['cpus'][0]['apic']=1
    try:cpu(key,fake)
    except ValueError:pass
    else:raise ValueError('accepted false APIC')
    print(key,'false topology rejected')
    print(key,'processes',pids,'processor checks',total,'altered reports rejected, no 1117 indication')
for k in ['pff32','pff64']:
    validate(k)





