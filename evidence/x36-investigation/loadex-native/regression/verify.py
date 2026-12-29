from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='66824788b3f70630f1afab1b0e1b8d948b70ddb5','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
leaf='R\u00e9sum\u00e9 \u03a9 long file.bin'
dirs=['C:\\Users\\Owner\\Documents\\QA Alpha','C:\\Users\\Owner\\Documents\\QA Second']
names=[directory+'\\'+leaf for directory in dirs]
def one(bits,raw,fresh):
    need(len(raw)==4352,'size')
    h=struct.unpack_from('<1088I',raw)
    pid=h[1]
    need(pid,'process')
    exp=[bits,pid,fresh,1,127,1,1,1,1,1]
    exp+=([0]*10+[1]*4 if fresh else [1,1]+[1,1,32,1]*2+[0]*4)
    exp+=[0]*8
    for i,which in enumerate([0,0,0,1,-1,fresh,1-fresh,fresh,fresh,fresh,1,1,-1,-1,fresh,-1]):
        row=[0]*64
        small=i in (0,1,8,9)
        expected=names[which] if which>=0 else ''
        row[0]=len(expected)+int(small)
        row[1]=(87 if i==13 else 2) if which<0 else 0
        row[2]=94
        chars=bytearray(b'\xcd\x6a'*96)
        if expected and not small:
            buf=(expected+'\0').encode('utf-16le')
            chars[2:2+len(buf)]=buf
            if i>=5:row[2]=len(dirs[which])+1
            row[51:55]=[1,1,32,1]
            row[55:63]=struct.unpack_from('<8I',challenge,32*which)
        row[3:51]=struct.unpack('<48I',chars)
        exp.extend(row)
    exp.extend([0]*32) # trailing reserved words
    need(len(exp)==len(h),'coverage')
    wrong=[(i,e,x) for i,(e,x) in enumerate(zip(exp,h)) if e!=x]
    need(not wrong,f'{bits} second={fresh} field expected actual {wrong[:16]}')
    return pid
def paths(record,stage):
    disk=record['disk']
    for i,name in enumerate(names):
        native=name[2:].replace('\\','/')
        parent=native.rsplit('/',1)[0]
        if stage=='fresh':
            need(not any(n==parent or n.startswith(parent+'/') for n in disk['files']),'tree cleanup')
        else:
            need([n for n in disk['files'] if n.startswith(parent+'/')]==[native],'single long entry')
            f=disk['hashes'][native]
            body=challenge[i*32:(i+1)*32]
            need(f['size']==32 and f['sha256']==sha(body) and bytes.fromhex(f['hex'])==body,'V6 search target')
    need(challenge[:32]!=challenge[32:64],'distinct contents')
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
    case=fixtures['pthqa']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/pthqa.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-pthqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/pthqa.exe']['sha256']==case['files']['pthqa.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-pthqa','install-pthqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    imports=(w/key/'headers.log').read_text()
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and 'Symbol: InitCommonControls (' not in imports,'ordinal-only import')
    for stage in ('run','fresh'):
        paths(x[stage],stage)
    import copy
    for mode in ('alias','wrong'):
        alt=copy.deepcopy(x['run'])
        native=names[0][2:].replace('\\','/')
        if mode=='alias':alt['disk']['files'].append(native.rsplit('/',1)[0]+'/RESUME~1.BIN')
        else:alt['disk']['hashes'][native]['hex']=challenge[32:64].hex()
        try:paths(alt,'run')
        except ValueError:pass
        else:raise ValueError('accepted '+mode)
    total=0
    for other,src in ((False,raw),(True,fresh)):
        for i in set(range(1088))-{1}:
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
    print(key,'processes',pids,'lookup checks',total,'altered reports rejected, no 1117 indication')
for k in ['pth32','pth64']:
    validate(k)





