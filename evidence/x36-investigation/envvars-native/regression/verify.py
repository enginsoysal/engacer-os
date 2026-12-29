from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='e9f5bcdcfb14baa0b041caae3bcbd89f8b3a0a7a','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def mode(fresh):
    return 0x8001|((challenge[fresh]&1)<<1)
def one(bits,raw,fresh):
    need(len(raw)==256,'size')
    h=struct.unpack_from('<64I',raw)
    pid=h[1]
    need(pid,'process')
    active=mode(fresh)
    exp=[bits,pid,fresh,0,1,1,127]
    old=0
    for new in [1,2,32768,0,32771,0,3]:
        exp.extend([old,new]);old=new
    exp.extend([3,active])
    for i in range(2):
        child=h[25+i*12]
        need(child and child!=pid,'child pid')
        exp.extend([1,0,child,1,1,0,1,48+challenge[30+2*fresh+i]%32,1,1,active,0])
    exp.extend([active,0,87,active]+[0]*13)
    need(len(exp)==len(h),'coverage')
    wrong=[(i,e,x) for i,(e,x) in enumerate(zip(exp,h)) if e!=x]
    need(not wrong,f'{bits} second={fresh} field expected actual {wrong}')
    return pid
def children(bits,first,second,hashes):
    parents=[struct.unpack('<64I',v) for v in (first,second)]
    ids=[v[1] for v in parents]
    for i in range(4):
        parent=i//2
        child=parents[parent][25+12*(i%2)]
        ids.append(child)
        row=hashes['/Users/Owner/Documents/mode%d.bin'%i]
        raw=bytes.fromhex(row['hex'])
        start=mode(parent) if i%2==0 else 0
        exp=struct.pack('<16I',bits,child,i,start,start,2,2,32768,32768,1,challenge[30+i],48+challenge[30+i]%32,0,0,0,0)
        need(raw==exp and sha(raw)==row['sha256'] and row['size']==64,'child state '+str((i,struct.unpack('<16I',raw))))
    need(len(set(ids))==6,'six processes')
    return ids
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
    case=fixtures['errqa']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/errqa.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-errqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/child.exe']['sha256']==case['files']['child.exe']!=case['files']['errqa.exe'],'installed child')
            need(hashes[target+'/errqa.exe']['sha256']==case['files']['errqa.exe'],'actual PE')
        for i in range(4):
            leaf=docs+'mode%d.bin'%i
            need((leaf in hashes)==(index>=3+i//2),'child timing')
            if leaf in hashes:need(hashes[leaf]==x['boot1-end']['hashes'][leaf],'persistent child data')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-errqa','install-errqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    imports=(w/key/'headers.log').read_text()
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and 'Symbol: InitCommonControls (' not in imports,'ordinal-only import')
    disk=x['boot1-end']['hashes']
    print(key,'processes',children(bits,raw,fresh,disk),'inherited and default modes',[mode(0),0,mode(1),0])
    for i in range(4):
        leaf=docs+'mode%d.bin'%i
        for word in range(16):
            altered=bytearray.fromhex(disk[leaf]['hex']);altered[word*4]^=1
            fake={**disk,leaf:{'hex':altered.hex(),'size':64,'sha256':sha(altered)}}
            try:children(bits,raw,fresh,fake)
            except ValueError:pass
            else:raise ValueError('accepted changed child '+str((i,word)))
    total=0
    for other,src in ((False,raw),(True,fresh)):
        for i in set(range(64))-{1}:
            altered=bytearray(src)
            altered[4*i]^=1
            try:
                pair=(raw,altered) if other else (altered,fresh)
                report(bits,*pair)
                children(bits,*pair,disk)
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
    print(key,'processes',pids,'process error mode checks',total,'altered reports rejected, no 1117 indication')
for k in ['err32','err64']:
    validate(k)





