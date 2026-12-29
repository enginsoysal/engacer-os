from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='6021291be85cb11c38a040cf477a85f118809a9e','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
text='DATA-\u00e9\u03a9\u4eca-'+''.join(chr(65+n%26) for n in challenge[:8])
def one(bits,raw,fresh):
    need(len(raw)==3200,'size')
    h=struct.unpack_from('<800I',raw)
    pid=h[1]
    need(pid,'process')
    exp=[bits,pid,fresh,1,127,1,1]
    exp+=([0]*10 if fresh else [1,1,len('\ufeff[Base]\r\nNote=\u5171\u6709\r\n'.encode('utf-16le')),1]+[1]*6)
    exp+=[0,87]*3+([1]*4 if fresh else [0]*4)+[0]*5
    sections=['First','Second']
    keys=['Colour','Keep']
    cases=[text,'OtherValue','Saved','\u5171\u6709',text,'absent',sections,keys,sections,keys,text,text,['Base']+sections,sections,keys,keys]
    limits={8:7,9:4,10:6,11:1,13:2,14:2,15:13}
    if fresh:cases+=['absent','Saved','absent',['Keep'],['First'],['Base','First'],'\u00e9nd',text]
    for i,val in enumerate(cases):
        cap=limits.get(i,40)
        if isinstance(val,list):
            seq='\0'.join(val)+'\0'
            want=seq+'\0' if len(seq)<cap else seq[:cap-2]+'\0\0'
            count=len(seq) if len(seq)<cap else cap-2
        else:
            want=val[:cap-1]+'\0'
            count=len(want)-1
        data=bytearray(b'\xb7\x41'*60)
        data[2:2+len(want)*2]=want.encode('utf-16le')
        exp+=[count,*struct.unpack('<30I',data),0]
    exp+=[0]*((24-len(cases))*32)
    need(len(exp)==len(h),'coverage')
    wrong=[(i,e,x) for i,(e,x) in enumerate(zip(exp,h)) if e!=x]
    need(not wrong,f'{bits} second={fresh} field expected actual {wrong[:24]}')
    return pid
def audit(stage,hashes):
    import configparser
    fresh=stage=='fresh'
    for name in ('plain','wide'):
        row=hashes['/Users/Owner/Documents/'+name+'.ini']
        data=bytes.fromhex(row['hex'])
        need(sha(data)==row['sha256'] and len(data)==row['size'],'stored hash')
        need(data.startswith(b'\xff\xfe')==(name=='wide'),'BOM')
        body=data[2:].decode('utf-16le') if name=='wide' else data.decode('utf-8')
        need('\0' not in body,'unexpected NUL')
        config=configparser.ConfigParser(interpolation=None,strict=True)
        config.read_string(body)
        values={s.lower():dict(config[s]) for s in config.sections()}
        if name=='plain':
            expected={'first':{'keep':'Saved'}}
            if not fresh:
                expected['first']['colour']=text
                expected['second']={'colour':'OtherValue'}
        else:
            expected={'base':{'note':'\u00e9nd' if fresh else '\u5171\u6709'},'first':{'colour':text}}
            if not fresh:expected['second']={'del':'gone'}
        need(len(config.sections())==len(expected) and values==expected,'parsed file '+str(values))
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
    case=fixtures['iniqa']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/iniqa.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-iniqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/iniqa.exe']['sha256']==case['files']['iniqa.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-iniqa','install-iniqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    imports=(w/key/'headers.log').read_text()
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and 'Symbol: InitCommonControls (' not in imports,'ordinal-only import')
    for stage in ('run','fresh'):
        hashes=x[stage]['disk']['hashes']
        audit(stage,hashes)
        for f in ('plain','wide'):
            import copy
            altered=copy.deepcopy(hashes)
            row=altered['/Users/Owner/Documents/'+f+'.ini']
            data=bytes.fromhex(row['hex']).replace('Saved'.encode('utf-8'),b'Wrong').replace(text.encode('utf-16le'),('X'*len(text)).encode('utf-16le'))
            row.update(sha256=sha(data),hex=data.hex())
            try:audit(stage,altered)
            except ValueError:pass
            else:raise ValueError('accepted altered contents '+f)
    total=0
    for other,src in ((False,raw),(True,fresh)):
        for i in set(range(800))-{1}:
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
    print(key,'processes',pids,'profile checks',total,'altered reports rejected, no 1117 indication')
for k in ['ini32','ini64']:
    validate(k)





