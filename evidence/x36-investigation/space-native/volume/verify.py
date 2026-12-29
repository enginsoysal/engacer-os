from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='5602179f7a4c1d99a935d86dd55e52a2188047ae','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def amount(second):
    return 8193+4096*int(second)+challenge[7+int(second)]
def one(bits,raw,fresh):
    need(len(raw)==512,'size')
    h=struct.unpack_from('<128I',raw)
    pid=h[1]
    need(pid,'process')
    n=amount(fresh)
    g=0x57dd2678
    exp=[bits,pid,fresh,1,127,1,1,n]
    for err in (3,267):exp+=list(range(g,g+6))+[0,err]
    baseline=h[27];total=h[28]
    need(total>baseline>10,'volume range')
    for free in [baseline,baseline-((n+4095)//4096)-1,baseline]:
        exp+=[g,8,512,free,total,g+5,1,0]*4
    exp+=[1,1,n,1,1,1,2,0]
    need(len(exp)==len(h),'coverage')
    wrong=[(i,e,x) for i,(e,x) in enumerate(zip(exp,h)) if e!=x]
    need(not wrong,f'{bits} second={fresh} field expected actual {wrong}')
    return pid
def verify_storage(target,stage,raw,record,partition):
    from itertools import groupby
    start,last,blocks=partition
    need(start==2369536 and last>start and (last-start+1)//8==blocks,'volume span')
    total=blocks-1696
    second=stage=='fresh'
    n=amount(second)
    blob=bytes(challenge[(i+43*int(second))%128]^(i>>6) for i in range(n))
    path='/Users/Owner/Documents/probe-volume.tmp'
    groups=[(key,len(list(g))) for key,g in groupby(record['storage'])]
    need(groups and set(k for k,_ in groups)==set(record['catalogs']),'missing catalog')
    need(all(int(a[0])<int(b[0]) for a,b in zip(groups,groups[1:])),'nonmonotonic generation')
    def item(j):return record['catalogs'][groups[j][0]]
    def files(j):return item(j)['catalog']
    stable=[j for j in range(len(groups)) if groups[j][1]>=3 and files(j).get(path)==[n,sha(blob)]]
    need(stable,'missing occupied state '+str(groups))
    p=stable[-1]
    meta=[key for key,body in item(p)['companions'].items() if bytes.fromhex(body)[264:520].split(b'\0')[0]==path.encode()]
    need(len(meta)==1,'exactly one linked file record')
    side=meta[0]
    need(re.fullmatch(r'/Data/Windows/[0-9a-f]{32}/Files/m[0-9a-f]{32}',side),'metadata directory')
    def linkage(j):
        data=bytes.fromhex(item(j)['companions'][side])
        need(len(data)==552 and files(j)[side]==[552,sha(data)],'metadata digest')
        magic,user,filename,created,accessed,written,attr,res=struct.unpack('<Q256s256sQQQII',data)
        need(magic==0x314d464e4534314d and user.split(b'\0')[0]==b'/Users/Owner' and filename.split(b'\0')[0]==path.encode() and not attr&16,'metadata identity')
    def clean(j):return path not in files(j) and side not in files(j)
    earlier=[i for i in range(p) if clean(i)]
    later=[i for i in range(p+1,len(groups)) if clean(i)]
    need(earlier and later,'baseline and cleanup')
    a=earlier[-1];b=later[0]
    need(all(groups[i][1]>=3 for i in [a,p,b]),'insufficient stable samples '+str(groups))
    need(all(t not in record['disk']['files'] for t in (path,side)),'persistent file or metadata')
    directories=[side.rsplit('/',2)[0],side.rsplit('/',1)[0]]
    expected_dirs=set() if second else set(directories)
    need(set(item(b)['files'])==set(item(a)['files'])|expected_dirs and not (set(item(a)['files'])&expected_dirs),'initialization of metadata parents')
    need(set(directories)<=set(item(p)['files']) and set(directories)<=set(item(b)['files']),'metadata parents missing')
    prev=set(item(a)['files'])
    for j in range(a,b+1):
        need({k:v for k,v in files(j).items() if k not in (path,side)}==files(a),'concurrent file mutation')
        tree=set(item(j)['files'])-{path,side}
        need(prev<=tree and tree-prev<=expected_dirs,'unrelated tree mutation')
        need(directories[1] not in tree or directories[0] in tree,'detached metadata directory')
        prev=tree
        if path in files(j) and files(j)[path][0]:
            need(side in files(j) and directories[1] in tree,'missing metadata of occupied file')
        if side in files(j):linkage(j)
        if path in files(j):need(files(j)[path] in ([0,sha(b'')],[n,sha(blob)]),'unexpected file state')
    need(files(b)==files(a),'not restored')
    h=struct.unpack('<128I',raw)
    for i,j in enumerate([a,p,b]):
        used=sum((size+4095)//4096 for size,digest in files(j).values())
        for at in range(25+i*32,57+i*32,8):
            need(h[at:at+4]==(8,512,total-used,total),'guest disagrees with catalog')
    return [(groups[j],h[27+i*32],h[28+i*32]) for i,j in enumerate([a,p,b])]
def storage(target,stage,payload,row,partition):
    import copy
    print(stage,'V6 generation, observations, free and total',verify_storage(target,stage,payload,row,partition))
    for label in ('missing','unrelated','extra-tree','wrong-used','wrong-value','metadata-ignored','wrong-owner','stale'):
        r=copy.deepcopy(row);data=bytearray(payload)
        if label=='missing':r['storage']=[]
        elif label=='extra-tree':
            for cat in r['catalogs'].values():
                if '/Users/Owner/Documents/probe-volume.tmp' in cat['catalog']:
                    cat['files'].append('/Data/Windows/Unrelated')
        elif label=='unrelated':
            for cat in r['catalogs'].values():
                if '/Users/Owner/Documents/probe-volume.tmp' in cat['catalog']:
                    cat['catalog']['/Users/Owner/Documents/challenge.bin'][1]='f'*64
        elif label=='wrong-used':
            for cat in r['catalogs'].values():cat['catalog']['/Users/Owner/Documents/challenge.bin'][0]+=4096
        elif label=='wrong-value':
            for j in range(27,123,8):data[4*j]^=8
        elif label=='metadata-ignored':
            for j in range(59,91,8):struct.pack_into('<I',data,j*4,struct.unpack_from('<I',data,j*4)[0]+1)
        elif label=='wrong-owner':
            for cat in r['catalogs'].values():
                for key,body in cat['companions'].items():
                    if bytes.fromhex(body)[264:520].split(b'\0')[0]==b'/Users/Owner/Documents/probe-volume.tmp':
                        changed=bytearray.fromhex(body)
                        changed[15]^=1
                        cat['companions'][key]=changed.hex()
                        cat['catalog'][key][1]=sha(changed)
        else:r['storage']=r['storage'][::-1]
        try:verify_storage(target,stage,data,r,partition)
        except ValueError:pass
        else:raise ValueError('accepted '+label)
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
    case=fixtures['spcqa']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/spcqa.msi'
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
    from directory import check
    records,dirs=check(read(key+'/final-catalogs.json'),x)
    def require_empty(items):
        need(len(dirs)==2 and re.fullmatch('/Data/Windows/[0-9a-f]{32}',dirs[0]) and dirs[1]==dirs[0]+'/Files','metadata parents')
        for d in dirs:
            need(items[d]==(0,0,0,2),'directory occupies data')
            for stage in ['run','fresh']:
                states=x[stage]['catalogs']
                present=[d in states[gen]['files'] for gen in x[stage]['storage']]
                need(present==sorted(present) and present[-1] and present[0]==(stage=='fresh'),'directory lifespan')
                need(all(d not in cat['catalog'] for cat in states.values()),'directory reported as file')
    require_empty(records)
    for d in dirs:
        for bad in [(1696,1,1,2),(0,0,0,1)]:
            try:require_empty({**records,d:bad})
            except ValueError:pass
            else:raise ValueError('accepted nonempty or misclassified directory')
    actual={}
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-spcqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/spcqa.exe']['sha256']==case['files']['spcqa.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-spcqa','install-spcqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    imports=(w/key/'headers.log').read_text()
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and 'Symbol: InitCommonControls (' not in imports,'ordinal-only import')
    for stage in ('run','fresh'):
        storage(target,stage,raw if stage=='run' else fresh,x[stage],x['partition'])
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
    print(key,'processes',pids,'volume checks',total,'altered reports rejected, no 1117 indication')
for k in ['spc32','spc64']:
    validate(k)





