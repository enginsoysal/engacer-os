from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['profile']=='distros/engacer-m14-api10.json','profile input')
need(stamp['source']=='35afc9635fc8cd2ca1a68f851f41424c1fe1918e','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==512,'size')
    h=struct.unpack('<128I',raw)
    pid=h[1]
    need(pid,'process id')
    exp=[bits,pid,fresh,1,127,1,0,1060,0,1+fresh,0,0,1060,1,0]+[0]*113
    guard=0x12348765
    stopped=[16,1,0,0,0,0,0]
    exp[15:51]=[1,guard,*stopped,guard,0,998,1,0,5]+[guard]*7+[1,0]+[guard]*7+[6,0,6,0,998]
    if bits==64:
        exp[51:74]=[1,0,16,4,1,0,0,0,0,1,0,1,86,1,1,1,*stopped]
    exp[74:82]=[1,0,0,0,1060,1,0,6]
    if bits==32:exp=[bits,pid,fresh,1,127,1,0,123,0,1+fresh,0,0,123,0,123]+[0]*113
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
        got=checked(blob)
        want.update(got[:3]+got[5:])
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
    case=fixtures['svqqa']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/svqqa.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-svqqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/svqqa.exe']['sha256']==case['files']['svqqa.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-svqqa','install-svqqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    imports=(w/key/'headers.log').read_text()
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and 'Symbol: InitCommonControls (' not in imports,'ordinal-only import')
    if bits==64:
        def events(log):
            ids=set()
            for pid in pids:
                rows=re.findall(f'W8_PROCESS_CREATE parent=0x{pid:016x} child=0x([0-9a-f]+) machine=(amd64|i386)',log)
                need([v for _,v in rows]==['amd64','i386'],'worker then child '+str(rows))
                for state in (4,1):need(f'W8_SERVICE_STATUS pid=0x{rows[0][0]} state=0x{state:016x} error=0x0000000000000000' in log,'service status')
                for (i,_),code in zip(rows,[0,86]):
                    need(i not in ids and f'M142_CHILD_EXIT pid=0x{i} code=0x{code:016x}' in log,'child exit '+str((i,code)))
                    ids.add(i)
        events(log)
        for altered in [log.replace('machine=i386','machine=amd64'),log.replace('M142_CHILD_EXIT','omitted',1)]:
            try:events(altered)
            except ValueError:pass
            else:raise ValueError('accepted false service evidence')
        for d in (x['install-svqqa']['disk'],x['boot1-end']):
            for nm in ['worker.exe','child.exe']:need(d['hashes'][target+'/'+nm]['sha256']==case['files'][nm],'worker and helper')
    total=0
    for other,src in ((False,raw),(True,fresh)):
        for i in set(range(128))-{1}:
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
    print(key,'processes',pids,'REJECTED i386 status check / helper exit 86',total,'altered reports rejected, no 1117 indication')
for k in ['svq32','svq64']:
    validate(k)





