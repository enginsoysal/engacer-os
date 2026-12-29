from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='74586ebd3a2e3bf07ca91d37d91e8b47242b14d9','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==640,'size')
    h=struct.unpack_from('<160I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,1,0,fresh,0,127) and h[56]==1,'headers '+str(h[:12]))
    need(raw[64:192]==challenge,'challenge')
    need(h[8:11]==(0,2,0),'missing test child '+str(h[8:11]))
    need(h[11:15]==(0,8,0,0),'actual spawn result '+str(h[11:15]))
    return pid
def cpu(key,x):
    bits=32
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
def healthy(text):
    # A complete TSC percentile summary is telemetry, never an I/O status field.
    # Refuse to skip truncated, extra-field or out-of-order records.
    for line in text.splitlines():
        t=re.fullmatch(r'M3_DISPATCH_TSC samples=(0x[0-9a-f]{16}) min=(0x[0-9a-f]{16}) p50=(0x[0-9a-f]{16}) p95=(0x[0-9a-f]{16}) max=(0x[0-9a-f]{16})',line)
        if t:
            count,low,mid,high,top=[int(value,16) for value in t.groups()]
            if count and low<=mid<=high<=top:continue
        if re.search(r'M8_JOB_FAILED|M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',line,re.I):
            return False
    return True
tsc='M3_DISPATCH_TSC samples=0x0000000000000100 min=0x000000000000045d p50=0x0000000000000989 p95=0x0000000000005dc6 max=0x000000000013e58b'
need(healthy(tsc),'valid timing sample')
for bad in ['error=1117','status=0x0000045d','ERROR_IO_DEVICE','M8_JOB_FAILED','KERNEL_PANIC']:
    need(not healthy(tsc+'\n'+bad) and not healthy(tsc+' '+bad),'failed to reject '+bad)
need(not healthy(tsc.split(' p50')[0]),'truncated telemetry must still trigger')
print('Rejected 10 error-bearing records and a truncated TSC record')
def validate(key):
    bits=32
    x=read(key+'/observation.json')
    fixtures=read(Path(key).name+'/fixtures.json')
    case=fixtures['rectqa']
    ref=read('reference.json')['seal'+key[3:]]
    sup=read(key+'/supply.json')
    imports=(w/key/'imports.log').read_text()
    need(sup['msi']==ref['msi'] and sup['wrapped']==ref['stream'],'supplier input')
    need(sup['setup']==case['files']['setup.exe'] and 'IMAGE_FILE_MACHINE_I386' in imports,'child PE')
    for s in ('RegEnumKeyW','RegEnumValueW','RegDeleteKeyW','RegDeleteValueW','AdjustTokenPrivileges','LookupPrivilegeValueW','OpenProcessToken','SetFileSecurityW'):need('Symbol: '+s in imports,'import '+s)
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/rectqa.msi'
    target='/Applications/Windows/'+case['product']
    path=docs+'report.bin'
    log=(w/key/'boot1.log').read_text()
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and all('Symbol: '+sym+' (' in imports for sym in ['GetClientRect','EndPaint']),'ordinal and named supplier imports')
    need(log.count('M1410_PE32_UNSUPPORTED_IMPORT library=USER32.dll symbol=EndPaint')==2,'import boundary')
    need(x['build']==stamp['build'] and 'ENGINE_OS_KERNEL_ENTRY build='+stamp['build'] in log,'build')
    need(x['runtime']==stamp['runtime'] and len(x['runtime'])==3,'runtime')
    need(x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk'],'clone')
    need(healthy(log),'guest health')
    need(case['arch']==('Intel;1033' if bits==32 else 'x64;1033'),'installer architecture')
    need(target not in x['before']['files'],'clean')
    need(sha(challenge)==fixtures['challenge'],'seed')
    raw=(w/key/'report.bin').read_bytes()
    fresh=(w/key/'restart.bin').read_bytes()
    pids=report(bits,raw,fresh)
    actual={}
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-rectqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            z=hashes[target+'/setup.exe']
            need((z['sha256'],z['size'])==(sup['setup'],sup['size']),'child on disk')
            need(hashes[target+'/rectqa.exe']['sha256']==case['files']['rectqa.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-rectqa','install-rectqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in [0,*range(2,15),16,47]]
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
    print(key,'processes',pids,'negative launch, two supplier requests',len(spots),'altered reports rejected, no 1117 indication')
for k in ['geofirefox','geothunderbird']:
    validate(k)





