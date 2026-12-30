from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):
    f=w/n
    if str(n).endswith('/cpu.json') and not f.exists():
        import gzip
        return json.loads(gzip.decompress(f.with_suffix('.json.gz').read_bytes()))
    return json.loads(f.read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['profile']=='distros/engacer-m14-api10.json','profile input')
need(stamp['source']=='ee352e8ae50a59dafee89594021df8552d4d5f3c','source')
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
            need('IsWow64Process' in hist and 'IsWow64Process2' in hist,'missing Wow64 calls')
            need('WritePrivateProfileStringW' in hist[hist.index('IsWow64Process'):],'no post-query profile work')
    check(rows)
    def drop(ip):return [r for r in rows if int(r['ip'],16)!=ip]
    for bad in [drop(child),[dict(r,cpl=0) for r in rows],[dict(r,space='0') for r in rows],drop(0x40000000+16*next(i for i,t in enumerate(x['api_map']['kernel_slots']) if t[0]=='IsUserAnAdmin'))]:
        try:check(bad)
        except ValueError:pass
        else:raise ValueError('accepted missing child execution')
    print(key,'CPL3 parent',hex(ip),'child',hex(child),'once. Four trace mutations rejected.')
def returns(key,snapshot):
    rows=read(key+'/observed.json')
    def require(seq):
        need(len(seq)>=77,'partial API history')
        need(not any('issue' in r for r in seq),'unreadable arguments')
        events=[r for r in seq if r.get('space')==1]
        dll=[r for r in events if r.get('path','').endswith('\\System.dll')]
        need(len(dll)==13 and len(set(r['path'] for r in dll))==1,'one DLL, twelve lookups and one load')
        get,load=dll[:2]
        need(get['api']=='GetModuleHandleW' and get['result']==0 and get['last']==126,'first lookup sample')
        need(load['api']=='LoadLibraryExW' and load['result']==0x50000000 and load['flags']=='0x8','measured loader result')
        need(all(r['api']=='GetModuleHandleW' and r['result']==load['result'] for r in dll[2:]),'existing DLL reuse')
        exports=[r for r in events if r['api']=='GetProcAddress']
        system=[(r['name'],r['result']) for r in exports if r['module']=='0x50000000']
        need(system==[('Call',0x50001777)]*6+[('Free',0x5000166d)]+[('Call',0x50001777)]*3+[('Int64Op',0x500018d9),('Call',0x50001777)],'resolved supplier exports')
        api='IsProcessorFeaturePresent'
        table=snapshot['api_map']
        address=table['exports'][table['names'].index(api)]
        hits=[r for r in exports if r['name'].startswith(api)]
        need(len(hits)==2 and all(r['name']==api and r['result']==address for r in hits),'processor export')
        probes=[r for r in seq if r.get('api')==api]
        need(len(probes)==2,'processor count')
        for q in probes:
            need(q['feature']==10 and int(q['pc'],16)==address,'SSE2 entry')
            response=seq[seq.index(q)+1]
            need(response['api']=='FeatureReturn' and response['pc']==q['return_to'] and int(response['sp'],16)==int(q['sp'],16)+8 and response['result']==1,'returned true')
        version=[r for r in events if r['api']=='GetVersionExW']
        need(len(version)==1 and [version[0][k] for k in ('return_to','result','size','major','minor','build','platform')]==['0x50002bb9',1,284,10,0,19045,2],'version observation')
        addr={n:0x40000000+16*i for i,(n,_,_) in enumerate(table['kernel_slots'])}
        wow=['IsWow64Process2','IsWow64Process']
        req=[r for r in exports if r['name'].startswith('IsWow64Process')]
        need([r['name'] for r in req]==wow and all(r['result']==addr[r['name']] and r['module']=='0x40010000' for r in req),'wow exports')
        calls=[r for r in events if r['api'].startswith('IsWow64Process')]
        calls=[r for i,r in enumerate(calls) if not i or calls[i-1]!=r]
        need([r['api'] for r in calls]==wow and all(r['result']==1 and r['handle']=='0xffffffff' and int(r['pc'],16)==addr[r['api']]+7 for r in calls),'wow results')
        need((calls[0]['machine'],calls[0]['native'],calls[1]['machine'])==(0x14c,0x8664,1),'ABI response')
        uac=[r for r in events if r.get('path','').endswith('\\UAC.dll')]
        need(len(uac)==2 and all(r['path']==dll[0]['path'][:-10]+'UAC.dll' for r in uac),'plugin path')
        need([(r['api'],r['result'],r['last']) for r in uac]==[('GetModuleHandleW',0,126),('LoadLibraryExW',0x52000000,126)],'observed plugin handle and recorded last error (undefined on success)')
        need(seq.index(version[0])<seq.index(calls[0])<seq.index(calls[1])<seq.index(uac[0]),'machine query order')
    require(rows)
    import copy
    for api,k,v in [('IsProcessorFeaturePresent','feature',38),('FeatureReturn','result',0),('FeatureReturn','pc','0x0'),('GetProcAddress','result',0),('GetVersionExW','major',6),('LoadLibraryExW','result',0),('GetModuleHandleW','result',0x50000000),('IsWow64Process2','machine',0),('IsWow64Process2','native',0),('IsWow64Process','machine',0)]:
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
    for field in ('last','result'):
        altered=copy.deepcopy(rows)
        next(r for r in altered if r.get('api')=='LoadLibraryExW' and r['path'].endswith('\\UAC.dll'))[field]=1
        try:require(altered)
        except ValueError:pass
        else:raise ValueError('accepted false plugin '+field)
    print(key,'version, actual Wow64 responses and UAC return evidence, 13 mutations rejected')
def validate(key):
    bits=32
    x=read(key+'/observation.json')
    fixtures=read(Path(key).name+'/fixtures.json')
    case=fixtures['dupqa']
    ref=read('reference.json')['seal'+key[3:]]
    sup=read(key+'/supply.json')
    imports=(w/key/'imports.log').read_text()
    need(sup['msi']==ref['msi'] and sup['wrapped']==ref['stream'],'supplier input')
    need(sup['setup']==case['files']['setup.exe'] and 'IMAGE_FILE_MACHINE_I386' in imports,'child PE')
    for s in ('RegEnumKeyW','RegEnumValueW','RegDeleteKeyW','RegDeleteValueW','AdjustTokenPrivileges','LookupPrivilegeValueW','OpenProcessToken','SetFileSecurityW'):need('Symbol: '+s in imports,'import '+s)
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/dupqa.msi'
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
    need('fresh' not in x,'unexpected second launch')
    need(read(key+'/observed.json')[-1]=={'detach':'OK','cleared':15},'missing debugger detach')
    need('M142_ROOT_EXIT pid=0x000000000000000a code=0x0000000000000000' in log,'wrapper exit')
    rows=x['boot1-end']['hashes']
    raw=bytes.fromhex(rows[path]['hex'])
    need(rows[path]['sha256']==sha(raw) and docs+'restart.bin' not in rows,'parent report')
    parent=one(bits,raw,0)
    h=struct.unpack('<160I',raw)
    need(h[48:51]==(258,1,259),'wait timeout followed by still active')
    for disk in (x['install-dupqa']['disk'],x['boot1-end']):
        hashes=disk['hashes']
        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        z=hashes[target+'/setup.exe']
        need((z['sha256'],z['size'])==(sup['setup'],sup['size']),'child on disk')
        need(hashes[target+'/dupqa.exe']['sha256']==case['files']['dupqa.exe'],'actual PE')
    private=target+'/.Engacer/Temp/'+sha(b'/Users/Owner')[:32]+'/'
    plugins=[p for p in rows if p.startswith(private) and p.endswith('/UAC.dll')]
    need(len(plugins)==1,'plugin')
    q=plugins[0]
    origin=(w/key/'uac-imports.log').read_text()
    need('Origin: '+q+'\n' in origin and 'SHA-256: '+rows[q]['sha256']+'\n' in origin and rows[q]['size']==29120,'same plugin')
    names=re.findall(r'Symbol: (\w+)',origin)
    need(len(names)==78 and names[12]=='DuplicateHandle','static import list')
    table=x['api_map']
    known=set(table['names'])|{r[0] for r in table['kernel_slots']}
    missing=[n for n in names if n not in known]
    need(not missing and all(n in known for n in ('UnhookWindowsHookEx','CallNextHookEx','SetWindowsHookExW')) and 'LoadStringW' in known and 'GetPrivateProfileIntW' in known and 'DuplicateHandle' in known and 'OpenProcess' in known,'static name coverage')
    print(key,'static import name gaps (not a loader stop trace)',missing)
    folder=q[:-7]
    need(rows[folder+'options.ini']['size']>0,'no options profile')
    samples=[json.loads(i) for i in (w/key/'progress.jsonl').read_text().splitlines()]
    def growth(samples):
        need(len(samples)>=2,'insufficient sampling')
        for sample in samples:
            need(set(sample)=={'utc','generation','files'},'metadata')
            for k,v in sample['files'].items():
                need(k.startswith(folder) and k.endswith('.ini') and set(v)=={'bytes','sha256'} and v['bytes']>0 and re.fullmatch('[a-f0-9]{64}',v['sha256']),'INI metadata only')
        need(all(a['generation']<=b['generation'] and a['utc']<b['utc'] for a,b in zip(samples,samples[1:])),'out of order')
        a,b=samples[0],samples[-1]
        need(a['generation']<b['generation'] and any(k in b['files'] and b['files'][k]['bytes']>v['bytes'] and b['files'][k]['sha256']!=v['sha256'] for k,v in a['files'].items()),'no growth')
    growth(samples)
    for mutation in (samples[::-1],[{**q,'files':samples[0]['files']} for q in samples]):
        try:growth(mutation)
        except ValueError:pass
        else:raise ValueError('accepted false progress')
    print(key,'generations',samples[0]['generation'],samples[-1]['generation'],'real INI growth, time reversal and constant data rejected')
    def sequence(log):
        off=0
        markers=[f'M142_CHILD_CREATED command=0x0000000000000003 pid=0x{h[13]:016x}',f'W8_PROCESS_CREATE parent=0x{parent:016x} child=0x{h[13]:016x} machine=i386','PE32_DLL_MAP path='+folder+'System.dll base=0x0000000050000000']
        markers+=['PE32_DLL_MAP path='+q+' base=0x0000000052000000','PE32_DLL_UNMAP base=0x0000000052000000']*2
        for marker in markers:
            pos=log.find(marker,off)
            need(pos>=0,'missing '+marker)
            off=pos+len(marker)
    if key=='dupfirefox':
        for name in ('nsJSON.dll','AppAssocReg.dll'):
            item=folder+name
            listing=(w/key/(name+'-imports.log')).read_text()
            need('Origin: '+item+'\nSHA-256: '+rows[item]['sha256']+'\nBytes: '+str(rows[item]['size'])+'\n' in listing,'import inventory '+name)
            if name=='nsJSON.dll':
                need('Symbol: HttpQueryInfoW' in listing.split('Name: WININET.dll')[1].split('}')[0],'WinINet import')
    def bind(log):
        finish='PE32_DLL_UNMAP base=0x0000000052000000'
        begin='PE32_DLL_MAP path='+q+' base=0x0000000052000000'
        extension='PE32_DLL_MAP path='+folder+'nsJSON.dll base=0x0000000052000000'
        failure='PE32_BIND_ERROR library=WININET.dll symbol=HttpQueryInfoW error=0x000000000000007e'
        qty=25 if key=='dupfirefox' else 0
        need(log.count('PE32_BIND_ERROR')==qty and log.count(failure)==qty and log.count(extension)==qty,'observed failed plugin count')
        triplet=extension+'\n'+failure+'\n'+finish+'\nPE32_MODULE_FAILURE name=nsJSON.dll error=0x000000000000007e\n'
        assoc='PE32_DLL_MAP path='+folder+'AppAssocReg.dll base=0x0000000052000000'
        need((triplet*21+assoc+'\n'+finish+'\n'+triplet*4 in log and log.count(assoc)==1) if qty else assoc not in log,'actual plugin lifetimes')
        pairs=log.split(begin)
        need(len(pairs)==3 and log.count(finish)==2+qty+int(qty>0),'two actual UAC lifetimes')
        for pair in pairs[1:]:
            before,sep,_=pair.partition(finish)
            need(sep and 'PE32_BIND_ERROR' not in before and 'PE32_MISSING_EXPORT library=user32.dll symbol=AllowSetForegroundWindow' in before and 'PE32_MISSING_EXPORT library=advapi32.dll symbol=OpenThreadToken' in before,'runtime lookup diagnostics')
        if qty:need(log.rfind(begin)<log.index(extension),'wrong order')
    def startup(log):
        names='UXTHEME USERENV SETUPAPI APPHELP PROPSYS DWMAPI CRYPTBASE OLEACC CLBCATQ NTMARTA SHFOLDER SHLWAPI'.split()
        calls=['PE32_MODULE_FAILURE name='+name+'.dll error=0x000000000000007e' for name in names]
        start,sep,later=log.partition('W8_PROCESS_CREATE')
        need(sep and 'PE32_MODULE_FAILURE' not in start,'wrong child order')
        early,sep,more=later.partition('PE32_DLL_MAP')
        need(sep and [r for r in early.splitlines() if r.startswith('PE32_MODULE_FAILURE')]==calls and 'System.dll' in more.splitlines()[0],'startup module probe sequence until System.dll')
        expected=['SECUR32','SECUR32','RichEd20','RichEd32']+(['rpcrt4']+['nsJSON']*25 if key=='dupfirefox' else [])
        need([r for r in more.splitlines() if r.startswith('PE32_MODULE_FAILURE')]==['PE32_MODULE_FAILURE name='+name+'.dll error=0x000000000000007e' for name in expected],'later module errors')
    startup(log)
    for altered in [log.replace('PE32_MODULE_FAILURE name=SHFOLDER.dll', 'PE32_MODULE_FAILURE name=VERSION.dll error=0x000000000000007e\nPE32_MODULE_FAILURE name=SHFOLDER.dll',1),log.replace('name=RichEd20.dll','name=OTHER.dll',1),log.replace('name=UXTHEME.dll','name=OTHER.dll',1),log.replace('name=SHFOLDER.dll error=0x000000000000007e','name=SHFOLDER.dll error=0x000000000000007f',1),log.replace('PE32_MODULE_FAILURE name=SHLWAPI.dll','OMITTED')]:
        try:startup(altered)
        except ValueError:pass
        else:raise ValueError('accepted false startup module probe')
    print(key,'12 missing modules followed by System.dll, five module mutations rejected')
    bind(log)
    mutations=[log+'PE32_BIND_ERROR',log.replace('symbol=OpenThreadToken','symbol=absent'),log.replace('symbol=AllowSetForegroundWindow','symbol=absent')]
    if key=='dupfirefox':mutations.extend([log.replace('symbol=HttpQueryInfoW','symbol=absent',1),log.replace('symbol=HttpQueryInfoW error=0x000000000000007e','symbol=HttpQueryInfoW error=0x000000000000007f',1)])
    for altered in mutations:
        need(altered!=log,'ineffective mutation')
        try:bind(altered)
        except ValueError:pass
        else:raise ValueError('accepted false bind or lookup')
    sequence(log)
    for name in ('PE32_DLL_UNMAP','W8_PROCESS_CREATE','PE32_DLL_MAP path='+q):
        try:sequence(log.replace(name,'OMITTED',1))
        except ValueError:pass
        else:raise ValueError('accepted false event')
    returns(key,x)
    cpu(key,x)
    child=h[13]
    def outcome(log):
        exit=f'M142_CHILD_EXIT pid=0x{child:016x} code=0x00000000ffffffff'
        need(log.count(exit)==1 and log.index(exit)>log.index('PE32_DLL_UNMAP base=0x0000000050000000'),'actual child exit')
    outcome(log)
    for alt in (log.replace('M142_CHILD_EXIT','omitted'),log.replace('code=0x00000000ffffffff','code=0x0000000000000000')):
        try:outcome(alt)
        except ValueError:pass
        else:raise ValueError('accepted false child outcome')
    print(key,'actual child exit 0xffffffff, no 1117 indication, no installation claim')
for k in ['dupfirefox','dupthunderbird']:validate(k)


builder=(Path(__file__).parent/'diagmodule36.py').read_bytes()
manifest=json.loads((Path(__file__).parent/'native.json').read_bytes())
if hashlib.sha256(builder).hexdigest()!='4b156c8c6b3579603652a7a915cd303ae73151958ed744e264b17b6f0f72053f' or hashlib.sha256(builder.replace(b'\n',b'\r\n')).hexdigest()!=manifest['builder_sha256']:
    raise ValueError('developer builder')
