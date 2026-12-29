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
def expect(bits,raw,fresh,as_child=False):
    need(len(raw)==2048,'size')
    h=struct.unpack_from('<512I',raw)
    pid=h[1]
    need(pid,'process')
    seed=challenge[fresh*16:fresh*16+8]
    value='Case-'+''.join(chr(65+n%26) for n in seed[:4])+'-\u00e9-\u03a9-\U00010428-Fin'
    plain='Num-'+''.join(chr(48+n%10) for n in seed[4:])
    phrase='['+value+']-%QaMissing36%-'+plain
    words=[0]*512
    words[:3]=[bits,pid,fresh]
    def units(text):return len(text.encode('utf-16le'))//2
    def cell(at,text=None,expand=False,short=False):
        status=203 if text==None else 0
        count=0 if text==None else units(text)+int(expand or short)
        body=bytearray(b'\xcd\x6a'*64)
        if text!=None and not short:
            b=(text+'\0').encode('utf-16le')
            body[2:2+len(b)]=b
        words[at:at+34]=[count,status,*struct.unpack('<32I',body)]
    cell(166,value);cell(200,phrase,True)
    words[8:25]=[8,183,*plain.encode(),0,*([183]*6)]
    code=48+challenge[30+fresh]%32
    if as_child:
        words[25:29]=[1,1,1,code]
        cell(234,'child');cell(268)
    else:
        words[3:8]=[1,1,1,units(value)+1,units(phrase)+1]
        cell(438);cell(64);cell(98,value,False,True);cell(132,phrase,True,True)
        need(h[30]!=0 and h[30]!=pid,'child pid '+str(h[25:38]))
        words[25:38]=[1,1,127,1,0,h[30],1,1,0,1,code,1,1]
        words[38:45]=[1,1,1,0,87,0,87]
        cell(234,value);cell(268,phrase,True)
        cell(302,'Y');cell(336,'');cell(370);cell(404,'[%QA_Ev36%]-%QaMissing36%-'+plain,True)
    need(len(words)==512,'oracle layout')
    wrong=[(i,e,x) for i,(e,x) in enumerate(zip(words,h)) if e!=x]
    need(not wrong,f'{bits} second={fresh} child={as_child} field expected actual {wrong[:24]}')
    return pid
def one(bits,raw,fresh):
    return expect(bits,raw,fresh)
def children(bits,first,second,hashes):
    ids=[]
    for i,raw in enumerate([first,second]):
        h=struct.unpack('<512I',raw)
        row=hashes['/Users/Owner/Documents/env%d.bin'%i]
        child=bytes.fromhex(row['hex'])
        need(sha(child)==row['sha256'] and row['size']==2048,'child hash')
        need(expect(bits,child,i,True)==h[30],'PID association')
        ids.extend([h[1],h[30]])
    need(len(set(ids))==4,'distinct child identities')
    return ids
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
    case=fixtures['envqa']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/envqa.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-envqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/child.exe']['sha256']==case['files']['child.exe']!=case['files']['envqa.exe'],'installed child')
            need(hashes[target+'/envqa.exe']['sha256']==case['files']['envqa.exe'],'actual PE')
        for i in range(2):
            leaf=docs+'env%d.bin'%i
            need((leaf in hashes)==(index>=3+i),'child timing')
            if leaf in hashes:need(hashes[leaf]==x['boot1-end']['hashes'][leaf],'persistent child data')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-envqa','install-envqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    imports=(w/key/'headers.log').read_text()
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and 'Symbol: InitCommonControls (' not in imports,'ordinal-only import')
    disk=x['boot1-end']['hashes']
    print(key,'processes',children(bits,raw,fresh,disk),'inherited Unicode values and isolated child modifications')
    for i in range(2):
        leaf=docs+'env%d.bin'%i
        for word in range(512):
            altered=bytearray.fromhex(disk[leaf]['hex']);altered[word*4]^=1
            fake={**disk,leaf:{'hex':altered.hex(),'size':2048,'sha256':sha(altered)}}
            try:children(bits,raw,fresh,fake)
            except ValueError:pass
            else:raise ValueError('accepted changed child '+str((i,word)))
    total=0
    for other,src in ((False,raw),(True,fresh)):
        for i in set(range(512))-{1}:
            altered=bytearray(src)
            altered[4*i]^=1
            try:
                pair=(raw,altered) if other else (altered,fresh)
                report(bits,*pair)
                children(bits,*pair,disk)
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
    print(key,'processes',pids,'process environment checks',total,'altered reports rejected, no 1117 indication')
for k in ['env32','env64']:
    validate(k)





