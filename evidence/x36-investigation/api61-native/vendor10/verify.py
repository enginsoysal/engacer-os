from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['profile']=='distros/engacer-m14-api10.json','profile input')
need(stamp['source']=='c53d2125195f0ffe57eba74879f27694027485e5','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==640,'size')
    h=struct.unpack_from('<160I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,1,0,fresh,0,127) and h[56]==1,'headers '+str(h[:12]))
    need(raw[64:192]==challenge,'challenge')
    need(h[8:11]==(0,2,0),'missing test child '+str(h[8:11]))
    need(h[11:13]==(1,0) and h[13] and h[14] and h[13]!=pid,'actual child')
    need(h[48:53] in [(0,1,2,1,1),(258,1,259,1,1)],'timeout with still-active status or signalled process with exit 2')
    return pid
def cpu(key,x):
    bits=32
    cpus=x['cpus']
    need(sorted((v['cpu-index'],v['apic']) for v in cpus)==[(0,0),(1,1)],'vCPU topology')
    code=(w/Path(key).name/'headers.log').read_text()
    ip=sum(int(re.search(k+r': (0x[0-9A-Fa-f]+)',code)[1],16) for k in ('AddressOfEntryPoint','ImageBase'))
    rows=read(key+'/cpu.json')['records']
    imports=(w/key/'imports.log').read_text()
    child=sum(int(re.search(k+r': (0x[0-9A-Fa-f]+)',imports)[1],16) for k in ('AddressOfEntryPoint','ImageBase'))
    from timeline import timeline
    def check(sample):
        rows_by_pid=timeline(w/key,sample)
        for addr,space,hist in rows_by_pid[1::2]:
            need('GetUserDefaultUILanguage' in hist and 'IsUserAnAdmin' in hist,'not executed in child')
            need('IsProcessorFeaturePresent' in hist and 'GetVersionExW' in hist,'CPU and version functions absent')
            need(hist[-1]=='ExitProcess' and 'MessageBoxIndirectW' in hist,'no final observations')
    check(rows)
    def drop(ip):return [r for r in rows if int(r['ip'],16)!=ip]
    for bad in [drop(child),[dict(r,cpl=0) for r in rows],[dict(r,space='0') for r in rows],drop(0x40000000+16*next(i for i,t in enumerate(x['api_map']['kernel_slots']) if t[0]=='IsUserAnAdmin'))]:
        try:check(bad)
        except ValueError:pass
        else:raise ValueError('accepted missing child execution')
    print(key,'CPL3 parent',hex(ip),'child',hex(child),'twice. Four trace mutations rejected.')
def exits(log,raw,fresh):
    need('M1410_PE32_UNSUPPORTED_IMPORT' not in log and 'M1410_PE32_UNSUPPORTED_ORDINAL' not in log,'static import')
    offset=0
    for b in (raw,fresh):
        h=struct.unpack('<160I',b)
        pid=h[13]
        seq=[f'M142_CHILD_CREATED command=0x0000000000000003 pid=0x{pid:016x}',f'W8_PROCESS_CREATE parent=0x{h[1]:016x} child=0x{pid:016x} machine=i386',
            f'M142_CHILD_EXIT pid=0x{pid:016x} code=0x0000000000000002']
        for token in seq:
            at=log.find(token,offset)
            need(at!=-1,'missing or misordered '+token)
            offset=at+len(token)
    need(log.count('M142_CHILD_EXIT')==2,'child count')

def report(bits,raw,fresh):
    a=one(bits,raw,0)
    b=one(bits,fresh,1)
    need(a!=b,'PID reuse')
    return a,b
def returns(key,snapshot):
    rows=read(key+'/observed.json')
    def require(seq):
        need('T02' in seq[-1]['debug_error'],'documented QMP stop')
        need(not any('issue' in r for r in seq),'unreadable arguments')
        events=[r for r in seq if r.get('space')==1]
        dll=[r for r in events if r.get('path','').endswith('\\System.dll')]
        need(len(dll)==12 and len(set(r['path'] for r in dll))==1,'one DLL, eleven lookups and one load')
        get,load=dll[:2]
        need(get['api']=='GetModuleHandleW' and get['result']==0 and get['last']==126,'first lookup sample')
        need(load['api']=='LoadLibraryExW' and load['result']==0x50000000 and load['flags']=='0x8','measured loader result')
        need(all(r['api']=='GetModuleHandleW' and r['result']==load['result'] for r in dll[2:]),'existing DLL reuse')
        exports=[r for r in events if r['api']=='GetProcAddress']
        system=[(r['name'],r['result']) for r in exports if r['module']=='0x50000000']
        need(system==[('Call',0x50001777)]*6+[('Free',0x5000166d)]+[('Call',0x50001777)]*3+[('Int64Op',0x500018d9)],'resolved supplier exports')
        api='IsProcessorFeaturePresent'
        table=snapshot['api_map']
        address=table['exports'][table['names'].index(api)]
        hits=[r for r in exports if r['name'].startswith(api)]
        need(len(hits)==1 and hits[0]['name']==api and hits[0]['result']==address and hits[0]['return_to']=='0x5000165d','resolved processor export')
        probes=[r for r in seq if r.get('api')==api]
        need(len(probes)==1 and probes[0]['feature']==10 and int(probes[0]['pc'],16)==address,'measured SSE2 call')
        response=seq[seq.index(probes[0])+1]
        need(response['api']=='FeatureReturn' and response['pc']==probes[0]['return_to'] and int(response['sp'],16)==int(probes[0]['sp'],16)+8 and response['result']==1,'returned true to same caller')
        version=[r for r in events if r['api']=='GetVersionExW']
        need(len(version)==1 and [version[0][k] for k in ('return_to','result','size','major','minor','build','platform')]==['0x50002bb9',1,284,10,0,19045,2],'version observation')
        unresolved=['IsWow64Process2','IsWow64Process2W','IsWow64Process','IsWow64ProcessW']
        probes=[r for r in exports if r['name'].startswith('IsWow64Process')]
        need([r['name'] for r in probes]==unresolved and all(r['module']=='0x40010000' and r['result']==0 and r['last']==127 for r in probes),'unresolved architecture probes')
        cp=[r for r in exports if r['name']=='GetCurrentProcess']
        need(len(cp)==1 and cp[0]['result']!=0 and seq.index(version[0])<seq.index(cp[0])<seq.index(probes[0]) and seq.index(probes[-1])<seq.index(exports[-1]) and exports[-1]['name']=='Int64Op','order after version')
        msg=[r for r in seq if r.get('api')=='MessageBoxIndirectW']
        need(len(msg)==1 and msg[0]['title']==' Setup' and msg[0]['style']=='0x11' and msg[0]['size']==40,'dialog')
        if key=='apvthunderbird':need("requires Microsoft Windows 10 x64 or newer" in msg[0]['text'],'version text')
        else:need(msg[0]['text']=='','empty message on Firefox')
    require(rows)
    import copy
    for api,k,v in [('IsProcessorFeaturePresent','feature',38),('FeatureReturn','result',0),('FeatureReturn','pc','0x0'),('GetProcAddress','result',0),('GetVersionExW','major',6),('LoadLibraryExW','result',0),('GetModuleHandleW','result',0x50000000),('MessageBoxIndirectW','text','changed')]:
        altered=copy.deepcopy(rows)
        next(r for r in altered if r.get('api')==api and (api not in ('GetModuleHandleW','LoadLibraryExW') or r['path'].endswith('\\System.dll')) and (api!='GetProcAddress' or r['module']=='0x50000000'))[k]=v
        try:require(altered)
        except ValueError:pass
        else:raise ValueError('accepted false loader result')
    altered=[r.copy() for r in rows]
    next(r for r in altered if r.get('api')=='GetModuleHandleW' and r.get('result')==0x50000000 and r['path'].endswith('\\System.dll'))['result']=0
    try:require(altered)
    except ValueError:pass
    else:raise ValueError('accepted missing existing handle')
    for name in ('IsWow64Process2','IsWow64Process2W','IsWow64Process','IsWow64ProcessW'):
        altered=copy.deepcopy(rows)
        next(r for r in altered if r.get('name')==name)['result']=0x40000600
        try:require(altered)
        except ValueError:pass
        else:raise ValueError('accepted false '+name)
    print(key,'one load and ten reused handles, GetVersionExW 10.0.19045, four unresolved IsWow64Process* lookups after version, thirteen mutations rejected')
def validate(key):
    bits=32
    x=read(key+'/observation.json')
    fixtures=read(Path(key).name+'/fixtures.json')
    case=fixtures['apvqa']
    ref=read('reference.json')['seal'+key[3:]]
    sup=read(key+'/supply.json')
    imports=(w/key/'imports.log').read_text()
    need(sup['msi']==ref['msi'] and sup['wrapped']==ref['stream'],'supplier input')
    need(sup['setup']==case['files']['setup.exe'] and 'IMAGE_FILE_MACHINE_I386' in imports,'child PE')
    for s in ('RegEnumKeyW','RegEnumValueW','RegDeleteKeyW','RegDeleteValueW','AdjustTokenPrivileges','LookupPrivilegeValueW','OpenProcessToken','SetFileSecurityW'):need('Symbol: '+s in imports,'import '+s)
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/apvqa.msi'
    target='/Applications/Windows/'+case['product']
    path=docs+'report.bin'
    log=(w/key/'boot1.log').read_text()
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and all('Symbol: '+sym+' (' in imports for sym in ['WritePrivateProfileStringW','GetPrivateProfileStringW']),'ordinal and named supplier imports')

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
    exits(log,raw,fresh)
    def maps(log):
        names=[]
        for payload in [raw,fresh]:
            child=struct.unpack_from('<I',payload,13*4)[0]
            start=log.index(f'M142_CHILD_CREATED command=0x0000000000000003 pid=0x{child:016x}')
            end=log.index(f'M142_CHILD_EXIT pid=0x{child:016x}',start)
            tag='PE32_DLL_MAP path='+target+'/.Engacer/Temp/'+sha(b'/Users/Owner')[:32]+'/'
            loads=re.findall(re.escape(tag)+r'(ns[a-z][0-9]{4}\.TMP)/System\.dll base=0x([a-f0-9]+)',log[start:end])
            need(len(loads)==1 and len(set(loads))==1,'System.dll map count or path')
            for name in ('IsWow64Process2','IsWow64Process2W','IsWow64Process','IsWow64ProcessW'):
                need(log[start:end].count('PE32_MISSING_EXPORT library=kernel32.dll symbol='+name+'\n')==1,'missing export sample '+name)
            need('symbol=IsProcessorFeaturePresent' not in log[start:end],'processor API unexpectedly absent')
            names.append(loads[0][0])
            mark='PE32_DLL_UNMAP base=0x'+loads[0][1]
            need(int(loads[0][1],16)==0x50000000 and log[start:end].count(mark)==1 and log[start:end].index(mark)>log[start:end].index(tag),'one matching unmap after map')
        need(names[0]!=names[1],'separate plugin directories')
    maps(log)
    returns(key,x)
    for token in ('PE32_DLL_UNMAP base=', 'PE32_DLL_MAP path=','/System.dll base='):
        try:maps(log.replace(token,'OMITTED',1))
        except ValueError:pass
        else:raise ValueError('missing DLL activity accepted')
    for term in ['M142_CHILD_EXIT','M142_CHILD_CREATED','W8_PROCESS_CREATE']:
        try:exits(log.replace(term,'MISSING',1),raw,fresh)
        except ValueError:pass
        else:raise ValueError('accepted missing log '+term)
    for b in (raw,fresh):
        h=struct.unpack('<160I',b)
        print(key,'child',h[13],'parent wait and sample',h[48:51],'final serial exit 2')
    actual={}
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-apvqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            z=hashes[target+'/setup.exe']
            need((z['sha256'],z['size'])==(sup['setup'],sup['size']),'child on disk')
            need(hashes[target+'/apvqa.exe']['sha256']==case['files']['apvqa.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-apvqa','install-apvqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in [0,*range(2,13),16,47,48,49,50,51,52,56]]
    for spot in spots:
        altered=bytearray(raw)
        altered[spot]^=1
        try:report(bits,altered,fresh)
        except ValueError:pass
        else:raise ValueError('accepted changed byte '+str(spot))
    cpu(key,x)
    import copy
    fake=copy.deepcopy(x)
    fake['cpus'][0]['apic']=1
    try:cpu(key,fake)
    except ValueError:pass
    else:raise ValueError('accepted false APIC')
    print(key,'false topology rejected')
    print(key,'processes',pids,'missing-child control, two actual supplier exits 2',len(spots),'altered reports rejected, no 1117 indication')
for k in ['apvfirefox','apvthunderbird']:
    validate(k)





