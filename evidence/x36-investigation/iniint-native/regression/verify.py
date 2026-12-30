from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='62bc64d056143b56d8e5cd5b7b38cce7c9a37f2c','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==1216,'size')
    h=struct.unpack_from('<304I',raw)
    pid=h[1]
    need(pid and h[62] and pid!=h[62],'process')
    exp=[0]*304
    exp[:7]=[bits,pid,fresh,1,127,1,127]
    def success(b):
        m=0x14c if b==32 else 0
        return [1,0,int(b==32),1,0,0x129d0000|m,0xabcd8664,1,0,0x77770000|m]
    def fail(e):return [0,e,0x4654b937,0,e,0x129daacc,0xabcdaabb,0,e,0x77777777]
    exp[10:20]=exp[90:100]=success(bits)
    exp[20:30]=exp[80:90]=fail(6)
    exp[30:35]=[0,998,0,998,0x11223344]
    if bits in (32,64):
        exp[35:39]=[1,1,1,1]
        exp[40:50]=fail(5)
        exp[50:60]=success(bits)
    child=96-bits
    exp[60:70]=[1,0,h[62],1,1,0,1,child+challenge[child//8]%24,1,1]
    exp[70:80]=success(child)
    exp[100:102]=[1,1]
    if bits==32:exp[102:104]=[0x40002000,0x40000fa0]
    for i in [104,117,136,166,169,215,241,256,271]:exp[i:i+3]=[1,0,1]
    for i in [130,172,175,238,274]:exp[i:i+3]=[0,5,0]
    for i in [133,212]:exp[i:i+3]=[0,50,0]
    exp[159:162]=[0,6,0]
    exp[107:117]=success(bits)
    for i in (120,149,259):exp[i:i+10]=fail(5)
    for i in (139,228,277):exp[i:i+10]=fail(6)
    exp[162:165]=[1,1,1]
    exp[178:186]=[1,1,32,0,5,88,1,32]
    exp[188:196]=struct.unpack('<8I',challenge[fresh*32:fresh*32+32])
    exp[196:199]=[1,1,1]
    exp[200]=1
    for i in (202,218,245):exp[i:i+10]=success(child)
    exp[244]=1;exp[255]=1;exp[270]=1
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
    childip=sum(int(re.findall(k+r': (0x[0-9A-Fa-f]+)',code)[1],16) for k in ('AddressOfEntryPoint','ImageBase'))
    need(ip!=childip,'distinct addresses')
    want={ip,childip}
    if bits==32:
        blob=x['controls']
        from exports_check import checked
        want.update(checked(blob))
    need(all(r['cpl']==3 and int(r['ip'],16) in want and 'DPL=3 CS'+str((96-bits) if int(r['ip'],16)==childip else bits) in r['cs'] for r in rows),'guest entry mode')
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
    case=fixtures['dupqa']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/dupqa.msi'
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
    machine='amd64' if bits==32 else 'i386'
    def events(log):
        off=0
        children=set()
        for b in (raw,fresh):
            h=struct.unpack('<304I',b)
            children.add(h[62])
            for marker in (f'W8_PROCESS_CREATE parent=0x{h[1]:016x} child=0x{h[62]:016x} machine={machine}',f'M142_CHILD_EXIT pid=0x{h[62]:016x} code=0x{h[67]:016x}'):
                at=log.find(marker,off)
                need(at>=0,'absent '+marker)
                off=at+len(marker)
        need(len(children)==2 and not children.intersection(pids),'unique process identities')
    events(log)
    for token in (' machine='+machine,'M142_CHILD_EXIT pid='):
        try:events(log.replace(token,'OMITTED',1))
        except ValueError:pass
        else:raise ValueError('accepted changed process events')
    actual={}
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-dupqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/dupqa.exe']['sha256']==case['files']['dupqa.exe'],'actual PE')
            need(hashes[target+'/child.exe']['sha256']==case['files']['child.exe'],'child bytes')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-dupqa','install-dupqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    imports=(w/key/'headers.log').read_text()
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and 'Symbol: InitCommonControls (' not in imports,'ordinal-only import')
    total=0
    for other,src in ((False,raw),(True,fresh)):
        for i in set(range(304))-{1,62}:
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
    print(key,'processes',pids,'duplication checks',total,'altered reports rejected, no 1117 indication')
for k in ['dup32','dup64']:
    validate(k)





