import re
from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['profile']=='distros/engacer-desktop-m14-stage14.json','profile input')
need(stamp['source']=='c53d2125195f0ffe57eba74879f27694027485e5','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==1200,'size')
    h=struct.unpack_from('<300I',raw)
    pid=h[1]
    need(pid,'process')
    folder=r'C:\Users\Owner\AppData\Temp\kit\TraceQA.dll'
    exp=[bits,pid,fresh,1,127,1,1]+([0,183,0,80] if fresh else [1,0,1,0])+[1,0,1,1,1,1,1,0,126,0,126,len(folder),len(folder),1]
    for a,b in struct.iter_unpack('<II',challenge[fresh*64:fresh*64+64]):
        exp.append(((a+0x4ab19cf3) ^ (b*73))&0xffffffff)
    exp+=[1]*8+[fresh,fresh]
    need(len(exp)==43,'fields')
    buf=bytearray(struct.pack('<300I',*(exp+[0]*(300-len(exp)))))
    for index,fmt in [(64,'utf-16le'),(195,'ascii')]:
        text=folder.encode(fmt)
        buf[index*4:index*4+len(text)]=text
    exp=struct.unpack('<300I',buf)
    need(len(exp)==len(h),'coverage')
    wrong=[(i,e,x) for i,(e,x) in enumerate(zip(exp,h)) if e!=x]
    need(not wrong,f'{bits} second={fresh} field expected actual {wrong[:24]}')
    return pid
def require_samples(visits,once):
    need(all(count>=(1 if addr in once else 2) for addr,count in visits.items()),'missing user-mode entry '+repr(visits))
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
    # Cleanup runs once in the second process, after verifying the file from the first.
    once={hex(0x40000000+16*i) for i,(name,argc,lib) in enumerate(blob['kernel_slots']) if name in ('DeleteFileW','RemoveDirectoryW')} if bits==32 else set()
    need(once<=set(visits) and len(once)==(2 if bits==32 else 0),'missing cleanup mapping')
    require_samples(visits,once)
    for addr in sorted(once):
        altered={**visits,addr:0}
        try:require_samples(altered,once)
        except ValueError:pass
        else:raise ValueError('accepted missing cleanup PC '+addr)
        print(key,'removed cleanup sample rejected',addr)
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
    case=fixtures['mtpqa']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/mtpqa.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-mtpqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/mtpqa.exe']['sha256']==case['files']['mtpqa.exe'],'actual PE')
            for nm in ['tree.dll','leaf.dll']:
                need(hashes[target+'/'+nm]['sha256']==case['files'][nm],'actual '+nm)
        saved=[name for name in hashes if name.lower().endswith('/traceqa.dll')]
        if index==3:
            need(len(saved)==1 and re.fullmatch(re.escape(target)+r'/\.Engacer/Temp/[0-9a-f]{32}/kit/TraceQA\.dll',saved[0]),'private DLL location '+str(saved))
            need(hashes[saved[0]]['sha256']==case['files']['leaf.dll'],'identical private DLL bytes')
        else:need(not saved,'staging or cleanup state')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-mtpqa','install-mtpqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    imports=(w/key/'headers.log').read_text()
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and 'Symbol: InitCommonControls (' not in imports,'ordinal-only import')
    total=0
    for other,src in ((False,raw),(True,fresh)):
        for i in set(range(300))-{1}:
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
    print(key,'processes',pids,'temp module checks',total,'altered reports rejected, no 1117 indication')
for k in ['mtp32','mtp64']:
    validate(k)





