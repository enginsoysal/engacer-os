from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='d77e9368ba4de36a65aca33389490070ea8d51b2','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def positions(fresh):
    return (70+challenge[0]%13,18+challenge[1]%12) if fresh else (24,76)
def one(bits,raw,fresh):
    need(len(raw)==256,'size')
    h=struct.unpack_from('<64I',raw)
    pid=h[1]
    need(pid,'process')
    def at(i,*want):
        need(h[i:i+len(want)]==want,f'{bits} second={fresh} field {i} expected {want} got {h[i:i+len(want)]}')
    at(0,bits,pid,fresh,1,127,1,1,1,1,1)
    at(10,0,87,0,50,0,1411,1,1,1,1)
    at(20,0xfa2e4c01,0x8612cabd,0x6da874e3,0x1244e2ff,0,1407,1,0,0,0)
    a,b=positions(fresh)
    at(30,a,0,a,int(bits==64),a,b,a,b,int(bits==64),b)
    at(40,1,0,1400,0,1411 if bits==32 else 0,fresh,*([0]*18))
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
        exports=struct.unpack('<6I',bytes.fromhex(blob['prefix']))
        need(list(exports)==blob['exports'] and len(set(exports))==6 and all(0x40002018<=v<0x4000a000 for v in exports),'x86 control addresses')
        want.update(exports)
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
    case=fixtures['progressqa']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/progressqa.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-progressqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/progressqa.exe']['sha256']==case['files']['progressqa.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-progressqa','install-progressqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    import pixels
    imports=(w/key/'headers.log').read_text()
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and 'Symbol: InitCommonControls (' not in imports,'ordinal-only import')
    for stage in ('run','fresh'):
        try:pixels.validate(w/key,stage,x[stage]['frames'],positions(stage=='fresh'))
        except ValueError as exc:
            if 'no matching QMP progress bar' not in str(exc):raise
            if bits==32:
                for rec in x[stage]['frames']:
                    image=pixels.measurements(w/key/rec['name'])
                    need(not any(bar[2]==(42,157,143) for bar in image),'unexpected x86 color bar')
                print('REJECTED',key,stage,'no visible progress matching QMP captures')
            else:
                need(stage=='fresh','AMD64 first pair did not match')
                bars=[[b for b in pixels.measurements(w/key/rec['name']) if b[2]==(42,157,143)] for rec in x[stage]['frames']]
                need(any((143,192,(42,157,143),5,316) in row for row in bars) and any((143,192,(42,157,143),143,91) in row for row in bars),'height mismatch missing')
                print('REJECTED',key,stage,'correct widths 316 and 91, inconsistent visible height')
        else:need(bits==64 and stage=='run','unexpected visual success')
    total=0
    for other,src in ((False,raw),(True,fresh)):
        for i in set(range(46))-{1}:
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
    print(key,'processes',pids,'progress checks',total,'altered reports rejected, no 1117 indication')
for k in ['ctl32','ctl64']:
    validate(k)






import sys,subprocess
r=subprocess.run([sys.executable,'-B',w/'acceptance.py'],capture_output=True,text=True)
need(r.returncode and 'no matching QMP progress bar' in r.stderr,'original acceptance must fail')
print('REJECTED first x86 image, original acceptance detects absent pixels')
