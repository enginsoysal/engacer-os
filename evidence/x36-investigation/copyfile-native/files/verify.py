from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='2c2780fda1c0df7287dbc40a3a2d20e007d5d68e','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
names=['/Users/Owner/Documents/'+s+'.bin' for s in ('copy-original','copy-short','copy-normal','copy-overwrite','copy-existing','copy-readonly','bulk-src','bulk-dst')]
def expected():
    big=hashlib.shake_256(challenge).digest(64*1024*1024+12345)
    return list(first_bodies())+[big,big]
def first_bodies():
    for k in (0,1,0,1,4,5):
        n=(8251+challenge[0]) if not k else (257+challenge[1])
        yield bytes((challenge[(i*3+k*13)%128]^(i>>4)^k)&255 for i in range(n))
def one(bits,raw,fresh):
    need(len(raw)==384,'size')
    h=struct.unpack_from('<96I',raw)
    pid=h[1]
    need(pid,'process')
    exp=[bits,pid,fresh,1,127,1,1,1,1,8251+challenge[0],257+challenge[1]]
    exp+=([0]*20 if fresh else [1]*9+[0,80,0,5,0,32,0,2,1,1,0])
    exp+=[1]*6+[32,2,32,2,32,1,32,32]
    exp+=([1]*9+[0xffffffff]*8+[2]*8 if fresh else [0]*25)
    exp+=[0]*26
    need(len(exp)==len(h),'coverage')
    wrong=[(i,e,x) for i,(e,x) in enumerate(zip(exp,h)) if e!=x]
    need(not wrong,f'{bits} second={fresh} field expected actual {wrong}')
    return pid
def metadata(disk):
    result={}
    for path,entry in disk['hashes'].items():
        if '/Files/m' not in path or entry['size']!=552 or 'hex' not in entry:continue
        raw=bytes.fromhex(entry['hex'])
        magic,user,filename,created,accessed,written,attr,res=struct.unpack('<Q256s256sQQQII',raw)
        filename=filename.split(b'\0')[0].decode()
        if filename not in names:continue
        need(magic==0x314d464e4534314d and user.split(b'\0')[0]==b'/Users/Owner' and sha(raw)==entry['sha256'] and filename not in result,'metadata')
        result[filename]=(written,attr)
    return result
def validate_files(x,body):
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-cpyqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        files=disk['hashes']
        meta=metadata(disk)
        spans=[]
        for i,path in enumerate(names):
            present=index==3 or (index<3 and i==6)
            need((path in disk['files'])==present and (path in files)==present,'timing '+str((i,index)))
            if not present:continue
            f=files[path]
            need((f['size'],f['sha256'])==body[i][:2],'size or SHA-256 '+path)
            if i<6:need(bytes.fromhex(f['hex'])==body[i][2],'payload bytes')
            start=f['offset']
            need(start%4096==0 and start>0,'allocation alignment')
            spans.append((start,start+f['size']))
        ranges=sorted(spans)
        need(all(left[1]<=right[0] for left,right in zip(ranges,ranges[1:])),'overlapping copy')
        if index==3:
            need(set(meta)>=set(names[:6]),'missing metadata')
            for a,b in [(0,2),(1,3)]:
                need(meta[names[a]]==meta[names[b]] and meta[names[a]][0]!=0,'mtime and attribute '+str(meta))
            need(meta[names[5]][1]&1 and meta[names[1]][1]&2,'attribute flags')
        elif index>3:need(not meta,'orphaned metadata')
def copy_checks(x):
    import copy
    bodies=[(len(v),sha(v),v if i<6 else None) for i,v in enumerate(expected())]
    validate_files(x,bodies)
    print('independent source and copy, bytes and SHA-256',bodies[6][:2])
    for change in ['stale','wrong-sha','overlap','cleanup','metadata','tail']:
        wrong=copy.deepcopy(x)
        disk=wrong['run']['disk'];f=disk['hashes']
        if change=='stale':f[names[4]]=f[names[0]]
        elif change=='wrong-sha':f[names[7]]['sha256']='0'*64
        elif change=='overlap':f[names[7]]['offset']=f[names[6]]['offset']
        elif change=='cleanup':wrong['fresh']['disk']['files'].append(names[7])
        elif change=='tail':f[names[3]]['size']+=1
        else:
            for n,v in f.items():
                if '/Files/m' in n and names[2].encode().hex() in v.get('hex',''):
                    raw=bytearray.fromhex(v['hex']);raw[536]^=1;v.update(hex=raw.hex(),sha256=sha(raw))
        try:validate_files(wrong,bodies)
        except ValueError:pass
        else:raise ValueError('accepted '+change)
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
    case=fixtures['cpyqa']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/cpyqa.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-cpyqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/cpyqa.exe']['sha256']==case['files']['cpyqa.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-cpyqa','install-cpyqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    imports=(w/key/'headers.log').read_text()
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and 'Symbol: InitCommonControls (' not in imports,'ordinal-only import')
    copy_checks(x)
    total=0
    for other,src in ((False,raw),(True,fresh)):
        for i in set(range(96))-{1}:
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
    print(key,'processes',pids,'copy checks',total,'altered reports rejected, no 1117 indication')
for k in ['cpy32','cpy64']:
    validate(k)





