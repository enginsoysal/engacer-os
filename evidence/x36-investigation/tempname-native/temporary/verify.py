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
def fields(raw):
    need(len(raw)==3088,'size')
    h=struct.unpack_from('<80I',raw)
    return h,[raw[320+i*528:320+(i+1)*528] for i in range(5)]
def one(bits,raw,fresh):
    h,rows=fields(raw)
    pid=h[1]
    need(pid,'process')
    seed=challenge[fresh*32:fresh*32+32]
    base=rows[0].decode('utf-16le').split('\0')[0]
    need(re.fullmatch(r'C:\\Users\\Owner\\AppData\\(?:Local\\)?Temp\\',base,re.I),'guest TEMP '+base)
    absname=r'C:\Users\Owner\Documents\sample.txt'
    prefix='A'+chr(65+seed[0]%26)+chr(97+seed[1]%26)
    explicit=0x9a00|seed[2]
    first,second=h[20:22]
    need(first!=second and 0<first<=65535 and 0<second<=65535,'unique ids')
    names=[base,absname]+[base+start+f'{number:04X}.TMP' for start,number in [('Zed',explicit),(prefix,first),(prefix,second)]]
    for i,name in enumerate(names):
        expected=(name+'\0').encode('utf-16le')+b'\xcd\x6a'*(263-len(name))
        need(rows[i]==expected,'path/termination/guards '+str((i,name,rows[i][:125])))
    n=len(absname)
    exp=[bits,pid,fresh,1,127,1,1,1,1,len(base),n+1,n+1,1,0x6acd,0x6acd,n,n-10,explicit,1,2,first,second]+[1,1,0,1]*2+[1,1,128,1]*2+[1,1,1,2,1,2]+[0,87]*5+[0]*26
    need(len(exp)==len(h),'coverage')
    wrong=[(i,e,x) for i,(e,x) in enumerate(zip(exp,h)) if e!=x]
    need(not wrong,f'{bits} second={fresh} field expected actual {wrong}')
    need(raw[-128:]==challenge,'readback')
    return pid
def verify_storage(target,stage,raw,record):
    _,rows=fields(raw)
    leaves=[f.decode('utf-16le').split('\0')[0].split('\\')[-1].casefold() for f in rows[2:]]
    def pick(files):
        hits={}
        for name,val in files.items():
            leaf=name.split('/')[-1].casefold()
            if leaf not in leaves:continue
            need(leaf!=leaves[0],'explicit id created a file')
            need(leaf not in hits,'duplicate private and shared file')
            need(re.fullmatch(re.escape(target)+r'/\.Engacer/Temp/[0-9a-f]{32}/[^/]+',name,re.I),'outside private directory '+name)
            hits[leaf]=(name,val)
        return hits
    need(not pick(record['disk']['hashes']),'cleanup')
    history=record['storage']
    empty=None;found=False;path=None
    for i,sample in enumerate(history):
        hits=pick(sample['files'])
        if len(hits)!=2:continue
        one,two=[hits[l] for l in leaves[1:]]
        need(one[0].rsplit('/',1)[0]==two[0].rsplit('/',1)[0],'principal')
        def valid(v,b):return v['size']==len(b) and v['sha256']==sha(b) and bytes.fromhex(v['hex'])==b
        need(valid(two[1],b''),'control empty file changed')
        if valid(one[1],b'') and empty is None:empty=i;path=one[0]
        if valid(one[1],challenge) and not found:
            need(empty!=None and empty<i and path==one[0],'missing empty files before write')
            found=True
            print(stage,'V6 samples',empty,i,'first written while second empty',one[0],two[0])
    need(found,'no real V6 write')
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
    case=fixtures['tmpqa']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/tmpqa.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-tmpqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/tmpqa.exe']['sha256']==case['files']['tmpqa.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-tmpqa','install-tmpqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    imports=(w/key/'headers.log').read_text()
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and 'Symbol: InitCommonControls (' not in imports,'ordinal-only import')
    for stage in ('run','fresh'):
        payload=raw if stage=='run' else fresh
        verify_storage(target,stage,payload,x[stage])
        import copy
        wrong=copy.deepcopy(x[stage])
        for sample in wrong['storage']:
            sample['files']={}
        try:verify_storage(target,stage,payload,wrong)
        except ValueError:pass
        else:raise ValueError('accepted missing V6 observations')
    total=0
    for other,src in ((False,raw),(True,fresh)):
        for i in set(range(772))-{1}:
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
    print(key,'processes',pids,'temp path checks',total,'altered reports rejected, no 1117 indication')
for k in ['tmp32','tmp64']:
    validate(k)





