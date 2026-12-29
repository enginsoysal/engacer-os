from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='642f47c36bedcc43bae7a2682439b317c3ba50f3','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==640,'size')
    h=struct.unpack_from('<160I',raw)
    pid=h[1]
    need(pid,'process')
    def at(i,*want):
        need(h[i:i+len(want)]==want,f'{bits} second={fresh} field {i} expected {want} got {h[i:i+len(want)]}')
    at(0,bits,pid,fresh,1,127,*([1]*17),0,1814,1,1814,1,*([0]*13))
    for step in range(3):
        q=challenge[18*fresh+step*5]
        result=(((0x529acce9673f6400|q)^0x7281903fe4310000)+step)%(1<<bits)
        start=40+step*28
        at(start,1,1,int(step==0),4,1,1,1,2,1,6,1,1,10,1)
        if step:at(start+14,1,step,0,1,result&0xffffffff,result>>32,0,0,0)
        else:at(start+14,0,0,0,0,1,1,1,1,1)
        at(start+23,1,0,1,0,1400)
    at(124,*([0]*36))
    return pid
def cpu(key,x):
    bits=int(key[-2:])
    cpus=x['cpus']
    need(sorted((v['cpu-index'],v['apic']) for v in cpus)==[(0,0),(1,1)],'vCPU topology')
    code=(w/Path(key).name/'headers.log').read_text()
    ip=sum(int(re.search(k+r': (0x[0-9A-Fa-f]+)',code)[1],16) for k in ('AddressOfEntryPoint','ImageBase'))
    rows=read(key+'/cpu.json')['records']
    callback=int(re.search(r'ImageBase: (0x[0-9A-Fa-f]+)',code)[1],16)+int(re.search(r'Name: \S*on_message\S*\s+RVA: (0x[0-9A-Fa-f]+)',code)[1],16)
    need(ip!=callback,'distinct callback')
    want={ip,callback}
    if bits==32:
        blob=x['controls']
        exports=struct.unpack('<107I',bytes.fromhex(blob['prefix']))
        need(list(exports)==blob['exports'] and len(set(exports))==107 and all(0x40100000+428<=v<0x40100000+blob['size']<=0x40140000 for v in exports),'x86 control addresses')
        want.update(exports[:4]+exports[5:6]+exports[20:23]+exports[54:57]+exports[104:107])
    need(all(r['cpl']==3 and int(r['ip'],16) in want and 'DPL=3 CS'+str(bits) in r['cs'] for r in rows),'guest entry mode')
    visits={hex(v):sum(int(r['ip'],16)==v for r in rows) for v in want}
    need(min(visits.values())>=2,'missing user-mode entry '+repr(visits))
    need(visits[hex(callback)]>=10,'missing callback transitions')
    print(key,'CPL3 entries and callback '+hex(callback),visits)
def report(bits,raw,fresh):
    a=one(bits,raw,0)
    b=one(bits,fresh,1)
    need(a!=b,'PID reuse')
    return a,b
def validate(key):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    fixtures=read(Path(key).name+'/fixtures.json')
    case=fixtures['dlgqa']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/dlgqa.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-dlgqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/dlgqa.exe']['sha256']==case['files']['dlgqa.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-dlgqa','install-dlgqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    import pixels
    imports=(w/key/'headers.log').read_text()
    need('Type: DIALOG (ID 5)' in imports and 'Name: (ID 217)' in imports and 'Total Number of Resources: 1' in imports,'resource table')
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and 'Symbol: InitCommonControls (' not in imports,'ordinal-only import')
    for stage in ('run','fresh'):
        pixels.validate(w/key,stage,x[stage]['frames'],x[stage]['actions'])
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
    print(key,'processes',pids,'resource dialog checks',total,'altered reports rejected, no 1117 indication')
for k in ['dlg32','dlg64']:
    validate(k)





