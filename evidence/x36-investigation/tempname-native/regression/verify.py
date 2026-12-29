from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='9e5280703091adffa6fa099c56621b5181d5f215','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==832,'size')
    h=struct.unpack_from('<208I',raw)
    pid=h[1]
    need(pid,'process')
    seed=challenge[fresh*32:fresh*32+32]
    label=''.join(chr(65+n%26) for n in seed[:8])
    ansi=label+'\u0152\u0178\u00c9\u20ac'
    wide=label+'\u03a3\u0394\U00010400R'
    alias=label.lower()+'\u03c2\u03b4\U00010428r'
    def sign(a,b):
        x,y=a.casefold(),b.casefold()
        return int(x>y)-int(x<y)
    def cell(data,cap,guard):
        prefix=list(data[:cap-1])+[0]
        return [1,guard,guard,*prefix,*([guard]*(22-len(prefix)))]
    exp=[bits,pid,fresh,1,127,1,1,1,1]+cell(ansi.encode('cp1252'),22,0x9b)
    words=struct.unpack('<13H',wide.encode('utf-16le'))
    for cap in (1,5+seed[11]%5,12,14,20):
        exp+=cell(words,cap,0x98ac)
    a=ansi.encode('cp1252').decode('cp1252')
    b=ansi.lower().encode('cp1252').decode('cp1252')
    exp+=[sign(a,b),sign(wide,alias),sign(a[8:],b[8:]),sign(wide[8:],alias[8:]),sign(wide[10:],alias[10:]),sign('',b),sign(wide,'')]
    for x,y in [(a[:-1]+'C',b[:-1]+'d'),(wide[:-1]+'T',alias[:-1]+'u'),('\U00010401T','\U00010428u')]:
        exp+=[sign(x,y),sign(y,x)]
    exp+=[0,87]*4+[1,87,-1,87]*2+[1,0,ord(label[1]),1,0,ord(label[1])]+[0,87]*2+[0,87,0]*2+[0]*4
    need(len(exp)==len(h),'coverage')
    wrong=[(i,e,x) for i,(e,x) in enumerate(zip(exp,h)) if e&0xffffffff!=x]
    need(not wrong,f'{bits} second={fresh} field expected actual {wrong}')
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
    case=fixtures['lstqa']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/lstqa.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-lstqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/lstqa.exe']['sha256']==case['files']['lstqa.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-lstqa','install-lstqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    imports=(w/key/'headers.log').read_text()
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and 'Symbol: InitCommonControls (' not in imports,'ordinal-only import')
    total=0
    for other,src in ((False,raw),(True,fresh)):
        for i in set(range(208))-{1}:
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
    print(key,'processes',pids,'string checks',total,'altered reports rejected, no 1117 indication')
for k in ['lst32','lst64']:
    validate(k)





