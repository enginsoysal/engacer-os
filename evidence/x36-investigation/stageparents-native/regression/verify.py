from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['profile']=='distros/engacer-m14-api10.json','profile')
need(stamp['source']=='1d8d775dc41092d4f40e10656de8c77ba1335e46','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
temp='C:\\Users\\Owner\\AppData\\Temp\\'
leaf=''.join(chr(65+n%26) for n in challenge[:8])
def one(bits,raw,fresh):
    need(len(raw)==640,'size')
    h=struct.unpack_from('<160I',raw)
    pid=h[1]
    need(pid,'process')
    width=bits//8
    exp=[bits,pid,fresh,1,127]+[1]*5+[0]*6
    exp+=[0,183,16,0,0,5]*4
    exp+=[0,5,0xffffffff,5,0,5]*3
    exp+=[1,5]*3
    exp+=[1,16,1,len(temp)]
    exp+=[0]*5 if fresh else [1,1,1,128,1]
    exp+=[16,1,1,128,1,fresh,fresh]
    exp.extend(struct.unpack('<32I',challenge))
    exp.extend(struct.unpack('<48I',(temp+leaf).encode('utf-16le').ljust(192,b'\0')))
    need(len(exp)==len(h),'coverage')
    wrong=[(i,e,x) for i,(e,x) in enumerate(zip(exp,h)) if e!=x]
    need(not wrong,f'{bits} second={fresh} field expected actual {wrong[:24]}')
    return pid
def storage(target,stage,record):
    disk=record['disk']
    root=target+'/.Engacer/Temp/'+hashlib.sha256(b'/Users/Owner').hexdigest()[:32]+'/'+leaf
    hits=sorted(f for f in disk['files'] if leaf in f)
    path=root+'/proof.bin'
    if stage=='run':
        need(hits==[root,path],'private names')
        info=disk['hashes'][path]
        need(info['size']==len(challenge) and info['sha256']==sha(challenge) and bytes.fromhex(info['hex'])==challenge,'private payload')
    else:need(not hits,'private cleanup')
    for f in ['/Users','/Users/Owner','/Users/QASecond','/Users/QASecond/other.bin']:
        need(f in disk['files'],'retained '+f)
    need(disk['hashes']['/Users/QASecond/other.bin']['sha256']==sha(challenge[::-1]),'retained other fixture')
    for f in ['/Users/Owner/QA-Directory','/Users/QASecond/new','/Users/QASecond/new.bin','/Users/new.bin','/QA-not-allowed']:
        need(f not in disk['files'],'unexpected '+f)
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
    minima={address:2 for address in visits}
    if bits==32:
        # Cleanup of the shared challenge runs only in the second process.
        for index,(name,args,lib) in enumerate(blob['kernel_slots']):
            if name in ['CreateDirectoryW','RemoveDirectoryW','GetFileAttributesW','DeleteFileW']:
                minima[hex(0x40000000+index*16)]={'CreateDirectoryW':17,'RemoveDirectoryW':17,'GetFileAttributesW':18,'DeleteFileW':1}[name]
    def tracecheck(counts):
        need(all(counts.get(k,0)>=minimum for k,minimum in minima.items()),'missing user-mode entry '+repr(counts))
    tracecheck(visits)
    for k in minima:
        mutant=visits.copy()
        mutant[k]=minima[k]-1
        try:tracecheck(mutant)
        except ValueError:pass
        else:raise ValueError('accepted missing measurement')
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
    case=fixtures['ancqa']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/ancqa.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-ancqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/ancqa.exe']['sha256']==case['files']['ancqa.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-ancqa','install-ancqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    imports=(w/key/'headers.log').read_text()
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and 'Symbol: InitCommonControls (' not in imports,'ordinal-only import')
    for stage in ('run','fresh'):
        storage(target,stage,x[stage])
        import copy
        for mode in ('grant','foreign','duplicate'):
            alt=copy.deepcopy(x[stage])
            d=alt['disk']
            if mode=='grant':d['files'].append('/Users/new.bin')
            if mode=='foreign':d['hashes']['/Users/QASecond/other.bin']['sha256']=sha(challenge)
            if mode=='duplicate':d['files'].append('/Users/Owner/AppData/Temp/'+leaf)
            try:storage(target,stage,alt)
            except ValueError:pass
            else:raise ValueError('accepted '+mode)
    total=0
    for other,src in ((False,raw),(True,fresh)):
        for i in set(range(160))-{1}:
            altered=bytearray(src)
            altered[4*i]^=1
            try:report(bits,raw,altered) if other else report(bits,altered,fresh)
            except ValueError:total+=1
            else:raise ValueError('accepted changed field '+str(i))
    cpu(key,x)
    import copy
    fake=copy.deepcopy(x)
    fake['cpus'][0]['apic']=1
    try:cpu(key,fake)
    except ValueError:pass
    else:raise ValueError('accepted false APIC')
    print(key,'false topology rejected')
    print(key,'processes',pids,'directory checks',total,'altered reports rejected, no 1117 indication')
for k in ['anc32','anc64']:
    validate(k)





