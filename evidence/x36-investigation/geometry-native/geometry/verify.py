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
def geometry(fresh):
    a,b,c,d=challenge[4*fresh:4*fresh+4]
    return 146+a%92,101+b%70,422+c%83,222+d%64
def one(bits,raw,fresh):
    need(len(raw)==640,'size')
    h=struct.unpack_from('<160I',raw)
    pid=h[1]
    need(pid,'process')
    def at(i,*want):
        need(h[i:i+len(want)]==want,f'{bits} second={fresh} field {i} expected {want} got {h[i:i+len(want)]}')
    x,y,width,height=geometry(fresh)
    title='Title \u00c9 '+challenge[4*fresh:4*fresh+4].hex()
    at(0,bits,pid,fresh,1,127,*([1]*21))
    at(26,1,1,1,1,0,1)
    at(32,1,0,0,width-2,height-41,1,x,y,x+width,y+height)
    at(42,1,x+14,y+33,1,13,0xfffffff9)
    at(48,0,87,0,87,0,87,0,87)
    at(56,0,0,1,0,1,1,1,0)
    at(64,2,2,0,37,int(bits==64),1,len(title),len(title),3,12,12,1,2,2)
    at(78,1,0,0,1,1,0,0,0,1400,0,1400,0,1400)
    at(118,0x8614bcad,0x8744ab72)
    for offset,expected in [(96,'QA'),(100,title),(116,'Tit'),(120,'Hidden probe'),(136,'QA')]:
        encoded=(expected+'\0').encode('utf-16le')
        need(raw[offset*4:offset*4+len(encoded)]==encoded,'title '+repr((offset,expected,raw[offset*4:offset*4+len(encoded)])))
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
        exports=struct.unpack('<27I',bytes.fromhex(blob['prefix']))
        need(list(exports)==blob['exports'] and len(set(exports))==27 and all(0x4000206c<=v<0x4000a000 for v in exports),'x86 control addresses')
        want.update(exports[:6]+exports[16:])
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
    case=fixtures['rectqa']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/rectqa.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-rectqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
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

    import pixels
    imports=(w/key/'headers.log').read_text()
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and 'Symbol: InitCommonControls (' not in imports,'ordinal-only import')
    for stage in ('run','fresh'):
        pixels.validate(w/key,stage,x[stage]['frames'],geometry(stage=='fresh'))
    total=0
    for other,src in ((False,raw),(True,fresh)):
        for i in (set(range(91))-{1})|{96,100,104,116,118,119,120,136}:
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
    print(key,'processes',pids,'geometry checks',total,'altered reports rejected, no 1117 indication')
for k in ['geo32','geo64']:
    validate(k)





