from pathlib import Path
import copy,hashlib,json,re
w=Path(__file__).resolve().parent
def read(n):return json.loads((w/n).read_text(encoding="utf-8-sig"))
def need(cond,msg):
    if not cond:raise ValueError(msg)
def healthy(log):
    need(not re.search(r"KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b",log,re.I),"health")
def present(disk,path,digest):
    need(path in disk['files'] and disk['hashes'].get(path,{}).get('sha256')==digest,'missing/changed '+path)
stamp=read('native.json')
base=read('base.json')
refs=read('reference.json')
def expand(log):
    output=[]
    key=None
    run=0
    total=0
    for line in log.splitlines(True):
        if line.startswith("PE32_REPEAT36"):
            m=re.fullmatch(r'PE32_REPEAT36 pid=(0x[0-9a-f]+) api=(\S+) additional=(0x[0-9a-f]+)\n',line)
            need(m and m.groups()[:2]==key and run==8,'repeat without matching first eight')
            count=int(m[3],16)
            total+=count
            need(0<count and total<1000000,'repeat length outside recorded trace')
            output.append(f'PE32_CALL36 pid={m[1]} api={m[2]}\n'*count)
            run+=count
        else:
            if line.startswith('PE32_CALL36'):
                m=re.fullmatch(r'PE32_CALL36 pid=(0x[0-9a-f]+) api=(\S+)\n',line)
                need(m,'call record')
                run=run+1 if m.groups()==key else 1
                key=m.groups()
            output.append(line)
    return ''.join(output)
def params(log):
    fields={'OPEN':('access','share','security','create','flags','template'),'HEAP':('bytes','result','limit','pages'),'ATTRIBUTES':('flags',)}
    result={k:[] for k in fields}
    for l in log.splitlines():
        for k,names in fields.items():
            if l.startswith('PE32_'+k+'36 '):
                row=l.split()[1:]
                need(tuple(v.split('=')[0] for v in row)==names,'field names '+k)
                result[k].append(tuple(int(v.split('=')[1],16) for v in row))
    return result
def is_failure(api,rc):
    if api in ('CreateFileA','CreateFileW','GetFileAttributesW','WaitForSingleObject','WaitForMultipleObjects'):
        return rc==0xffffffff
    if api=='VariantClear':
        return (rc>>31)==1
    if api in ('SetLastError','GetLastError'):
        return False
    if api in ('WriteFile','CreateDirectoryW','SetFileAttributesW','DeleteFileW','CreateEventA','CreateEventW','ResetEvent','SetEvent','CreateThread','_beginthreadex','VirtualAlloc','FormatMessageW','FormatMessageA','SetEndOfFile'):
        return rc==0
    raise ValueError(api)
def diagnostic(log):
    events=[]
    messages=[]
    for line in log.splitlines():
        if line.startswith('PE32_RESULT36'):
            m=re.fullmatch(r'PE32_RESULT36 api=(\S+) result=(0x[0-9a-f]+) last=(0x[0-9a-f]+)',line)
            api=m[1];rc=int(m[2],16);last=int(m[3],16)
            events.append((api,rc,last,is_failure(api,rc)))
        if line.startswith('PE32_MESSAGE36'):
            m=re.fullmatch(r'PE32_MESSAGE36 flags=(0x[0-9a-f]+) code=(0x[0-9a-f]+)',line)
            messages.append((int(m[1],16),int(m[2],16)))
    return events,messages
def verify(short,x,ref,log):
    vendor=read(short+'-vendor.json')
    cert=read(short+'-check.json')
    need(cert['status']=='Valid' and cert['certificate']==vendor['certificate'] and cert['signer']==vendor['signer'],'certificate')
    need(x['sha256']==cert['sha256']==vendor['sha256']==ref['msi'] and cert['sha512']==vendor['line'].split()[0],'input')
    need(x['bytes']==ref['bytes']==cert['bytes'] and x['target']=='/Users/Owner/Downloads/'+ref['filename'],'target')
    need(x['build']==stamp['build'] and 'ENGINE_OS_KERNEL_ENTRY build='+stamp['build'] in log,'build')
    need(x['runtime']==stamp['runtime'] and len(x['runtime'])==3,'runtime')
    need(x['proof']['source_sha256']==x['proof']['clone_sha256']==base['disk'],'clone')
    need(ref['kind']==3074 and ref['key']=='WrappedExe' and ref['machine']=='i386','helper')
    sec=ref['sections']
    need(all(row['WX']==((int(row['flags'],16)&0xa0000000)==0xa0000000) for row in sec),'flags')
    mixed=sum(row['WX'] for row in sec)
    first=min(row['rawOffset'] for row in sec if row['rawBytes'])
    need(len(sec)==3 and mixed==2 and ref['tableEnd']<=first<=ref['headers'],'raw PE')
    need((first<ref['headers'])==(short=='thunderbird'),'header discrepancy')
    healthy(log)
    healthy(x['worker'])
    need(stamp['source']=='257db52df6f2934c1df9f0a825a91b20f856eba6' and all(f.startswith(('tests/m14/','evidence/x36-investigation/io-measurements/','evidence/x36-investigation/spawn-native/before/','evidence/x36-investigation/spawn-native/before2/')) for f in stamp['auxiliary_diff']),'source')
    need(x['review']['buttons'].count(12015)==1 and 12017 not in x['review']['buttons'],'review stage only')
    need(x['stage']['buttons'].count(12017)==1 and 12016 in x['stage']['buttons'],'Run after staging')
    phases=['review','stage','post']+(['cleanup'] if 'cleanup' in x else [])
    for phase in phases:
        r=x[phase]
        healthy(r['app']['notice'])
    for disk in [x['before']]+[x[p]['disk'] for p in phases]+[x['after']]:
        present(disk,x['target'],ref['msi'])
        for path,sha in stamp['runtime'].items():present(disk,path,sha)
        staged=[row for k,row in disk['hashes'].items() if '/InstallerStage/' in k]
        if disk is x['stage']['disk']:
            need(len(staged)==1 and staged[0]['sha256']==ref['stream'] and staged[0]['size']==ref['streamBytes'] and staged[0]['exactPayload'],'payload')
        else:need(not staged,'stage timing')
    literal=f"PE32 layout sections={len(sec)} mixed={mixed} image-bytes={ref['image']}"
    need(x['worker'].splitlines().count(literal)==1,'layout')
    prior=read('prior.json')
    need(prior['source']=='3cda1de61336efeb50f93ae524aa9c157d8ee326' and prior['source']!=stamp['source'] and prior['runtime']==stamp['runtime'],'build difference')
    rows=x['cpu']['records']
    need(all(row['cpl']==3 and re.search(r'CS\s*=\s*003b\b',row['cs'],re.I) for row in rows),'privilege')
    sequence=[int(row['ip'],16) for row in rows]
    need(sequence and sequence[0]==ref['base']+ref['entry'],'independent CPU entry')
    need(all(ip==ref['base']+ref['entry'] for ip in sequence),'entry address')
    need(all('DPL=3 CS32' in row['cs'] for row in rows),'i386 code')

    need(x['filter']==hex(ref['base']+ref['entry'])+'+1','trace filter')
    run=x['attempt']
    need(run['command']==run['control'][-1]==12017,'command')
    healthy(run['worker'])
    need(log.count(run['prefixEnd'])==1,'review boundary')
    offset=log.index(run['prefixEnd'])+len(run['prefixEnd'])
    after=log[offset:]
    before=log[:offset]
    need('M8_JOB_FAILED code=0x0000000000000032' in before,'review status')
    need('M8_PROCESS_FAULT' not in log and 'M8_JOB_DONE' not in log,'fault or unexpected completion')
    need('PE32_APP path=' not in before and 'PE32_SEAL36' not in before,'early launch')
    need(after.count('PE32_APP path=')==1 and after.count('M8_CPL3_CREATED command=0x0000000000000003')==1 and ref['product'] in after,'app path and dispatch count')
    need('PE32_SEAL36' in after,'seal')
    seal=re.findall(r'PE32_SEAL36 pid=(0x[0-9a-f]+) ip=(0x[0-9a-f]+) page=(0x[0-9a-f]+) old=(0x[0-9a-f]+) new=(0x[0-9a-f]+)',after)
    need(seal and len(seal)==after.count('PE32_SEAL36'),'seal record')
    pages=set()
    for pid,ip,page,old,new in seal:
        addr=int(page,16)
        need((int(pid,16),addr) not in pages,'repeated transition')
        pages.add((int(pid,16),addr))
        need(int(old,16)==0x8000000000000007 and int(new,16)==5,'transition')
        need(addr%4096==0 and addr-14<=int(ip,16)<addr+4096,'page and IP')
        need(any(row['WX'] and ref['base']+int(row['rva'],16)<=addr<ref['base']+int(row['rva'],16)+row['size'] for row in sec),'outside mixed image')
    need(int(seal[0][1],16)==ref['base']+ref['entry'],'entry')
    calls=re.findall(r'PE32_CALL36 pid=(0x[0-9a-f]+) api=(\S+)',after)
    need(all(pid==seal[0][0] for pid,_ in calls),'call pid')
    ips=[]
    for row in run['samples']:
        record='\n'.join(row['running'])
        need(re.search(r'CS\s*=\s*003b\b',record,re.I),'guest CS')
        ip=re.search(r'[RE]IP=([0-9a-f]+)\b',record,re.I)
        need(ip,'guest EIP')
        ips.append(int(ip[1],16))
    pid=seal[0][0]
    need(f"PE32_APP path=/Applications/Windows/{ref['product']}/.Engacer/Installer.exe pid={pid}" in after,'private image')
    need(all(row[0]==pid for row in seal),'sealing identity')
    need(f"M8_CPL3_CREATED command=0x0000000000000003 pid={pid}" in after,'CPL3')
    prefix=['LoadLibraryA']+['GetProcAddress']*77+['LoadLibraryA']+['GetProcAddress']*30
    middle='VirtualProtect VirtualProtect __set_app_type __p__fmode __p__commode _controlfp __getmainargs GetModuleHandleA GetProcAddress GetModuleHandleA GetProcAddress GetModuleHandleW GetProcAddress SetDefaultDllDirectories GetStartupInfoA GetModuleHandleA LoadLibraryW GetProcAddress SetDllDirectoryW FreeLibrary GetVersionExA malloc malloc malloc malloc GetCommandLineW malloc malloc free malloc free malloc free malloc free malloc free free malloc GetModuleFileNameW malloc free malloc CreateFileW ReadFile'.split()
    seq=[a for _,a in calls]
    need(seq[:len(prefix)+len(middle)]==prefix+middle,'API ordering')
    need([l for l in after.splitlines() if l.startswith('PE32_PROTECT36')]==[f'PE32_PROTECT36 base=0x0000000000400000 bytes=0x0000000000001000 mode=0x{v:016x} out=0x000000005fefffd8 ok=0x0000000000000001' for v in [4,2]],'header rights')
    need('PE32_MISSING_EXPORT' not in after,'export sequence')
    need([l for l in after.splitlines() if l.startswith('PE32_MODULE_FAILURE')]==['PE32_MODULE_FAILURE name=USER32.dll error=0x000000000000007e'],'module failure')
    need(seq.count('GetProcAddress')==115 and seq.count('ReadFile')=={'firefox':41,'thunderbird':56}[short],'file reads')
    need(seq.count('GlobalMemoryStatusEx')==1 and 'GlobalMemoryStatus' not in seq,'actual memory API')
    need('PE32_EXPORT_ORDINAL' not in after,'no unresolved ordinal')
    tail=seq[seq.index('VariantClear'):]
    need([tail.count(api) for api in ('VariantClear','CreateDirectoryW','CreateFileW','SetFileAttributesW','WriteFile','FormatMessageW')]==([15,39,15,15,0,1] if short=='firefox' else [11,26,11,11,0,1]),'after VariantClear')
    need(seq[-4:]==['LoadLibraryA','GetLastError','RaiseException','_XcptFilter'] and after.rindex('api=LoadLibraryA')<after.index('name=USER32.dll')<after.index('api=RaiseException'),'module order')
    need(f"M142_ROOT_EXIT pid={pid} code=0x00000000c06d007e" in after and after.rstrip().endswith("M8_JOB_FAILED code=0x00000000c06d007e"),'exit and rollback')
    from collections import Counter
    e,m=diagnostic(after)
    failed=[row[:3] for row in e if row[-1]]
    nf,nd,count=(15,24,109) if short=='firefox' else (11,15,84)
    need(len(e)==count and m==[(0x1300,0x8007000e)],'message request or result count')
    need(e[7]==('CreateFileW',0xffffffff,50,True) and failed[0]==e[7][:3] and not any(v[-1] for v in e[:7]),'first recorded failure')
    need(e[-2:]==[('FormatMessageW',0,317,True),('GetLastError',126,126,False)],'last measured failure')
    need(Counter(failed)==Counter({('CreateFileW',0xffffffff,50):nf,('SetFileAttributesW',0,50):nf,('CreateDirectoryW',0,183):nd,('FormatMessageW',0,317):1}),'error histogram')
    need(sum(api=='CreateFileW' and not flag for api,rc,last,flag in e)==2,'earlier file opens')
    data=params(after)
    need(data['OPEN']==[(0x80000000,1,0,3,128,0)]*2+[(0x40000000,3,0,3,0x02000000,0)]*nf,'open flags')
    need(data['ATTRIBUTES']==[(0x41ed8010,)]*nf,'attribute flags')
    heaps=data['HEAP']
    need([v[0] for v in heaps]==[1048576,524416,1048576,524416,1048576,33554560] and all(v[1] and v[2]==33554432 for v in heaps[:-1]),'heap sequence')
    need(heaps[-1]==(33554560,0,33554432,0x374 if short=='firefox' else 0x390),'failed reservation')
    need(after.rindex('PE32_HEAP36')<after.index('PE32_MESSAGE36'),'memory order')
    print(short,'first and final measured failures',failed[0],failed[-1],len(e))
    need(not x['installed'] and not x['removed'],'registration')
    need(not any(k.startswith('/Applications/Windows/') for k in x['after']['files']),'product residue')
    need(x['after']['hashes']['/Data/Windows/InstallGenerations/'+ref['product']]['generation']==1,'generation')
    print(short,'CPU trace:',[hex(v) for v in sequence])
    print(short,'pages',len(pages),'first dispatch',calls[:1],'QMP hits',len(ips),'inside image',sum(ref['base']<=ip<ref['base']+ref['image'] for ip in ips))

    return {'samples':len(run['samples']),'status':run['status'],'registered':x['installed']}
for short in ['firefox','thunderbird']:
    key='mio'+short
    x=read(key+'/observation.json')
    x['cpu']=read(key+'/cpu.json')
    ref=refs['seal'+short]
    log=(w/key/'guest.log').read_text(encoding='utf8')
    healthy(log)
    print(short,'repeat records',log.count('PE32_REPEAT36'))
    bad=log.replace('PE32_REPEAT36 pid=','PE32_REPEAT36 pid=0x9a',1)
    try:expand(bad)
    except ValueError:print('rejected altered repeat pid')
    else:raise ValueError('repeat mismatch accepted')
    log=expand(log)
    print(short,'memcmp records',log.count('api=memcmp\n'))
    prior=read('prior_dispatch.json')[short]
    seq=re.findall(r'PE32_CALL36 pid=0x[0-9a-f]+ api=(\S+)',log)
    i=prior['prefix_count']
    need(len(seq)==i and hashlib.sha256('\n'.join(seq[:i]).encode()).hexdigest()==prior['prefix_sha256'],'prior prefix')
    need(seq[:i].count('memcmp')==prior['memcmp'],'original repeated scans')
    print(short,'identical full dispatch order',i,seq[i:i+7])
    print(short,verify(short,x,ref,log))
    log=re.sub(r'(?m)^PE32_CALL36 pid=0x0000000000000009 api=memcmp\n','',log)
    verify(short,x,ref,log)
    for fault in ['worker','input','run','1117','flags','stream','path','seal','new-mode','api','job','cpl','entry','symbol','protect','module','read','io','msg','size','flags-open','attr','selector']:
        y,r,s=copy.deepcopy((x,ref,log))
        if fault=='worker':y['worker']=''
        if fault=='input':y['sha256']='0'*64
        if fault=='run':y['review']['buttons'].append(12017)
        if fault=='1117':s+='\ncode=1117\n'
        if fault=='flags':r['sections'][0]['flags']='0x40000000'
        if fault=='stream':r['stream']='0'*64
        if fault=='path':s=s.replace('PE32_APP path=','missing path=')
        if fault=='seal':s=s.replace('PE32_SEAL36','missingSeal')
        if fault=='new-mode':s=s.replace('new=0x0000000000000005','new=0x0000000000000007')
        if fault=='api':s=s.replace('api=LoadLibraryA','api=missing')
        if fault=='job':s=s.replace('M8_JOB_FAILED code=0x00000000c06d007e','M8_JOB_DONE')
        if fault=='cpl':y['cpu']['records'][0]['cpl']=0
        if fault=='entry':y['cpu']['records'][0]['ip']='0x42'
        if fault=='symbol':s=s.replace('api=GlobalMemoryStatusEx','api=GlobalMemoryStatus')
        if fault=='module':s=s.replace('name=USER32.dll','name=OTHER.dll')
        if fault=='protect':s=s.replace('mode=0x0000000000000004 out=', 'mode=X out=')
        if fault=='read':s=s.replace('api=ReadFile','api=X',1)
        if fault=='io':s=s.replace('result=0x00000000ffffffff last=0x0000000000000032','result=0x0000000000000001 last=0x0000000000000032',1)
        if fault=='size':s=s.replace('bytes=0x0000000002000080','bytes=0x0000000002000000',1)
        if fault=='flags-open':s=s.replace('flags=0x0000000002000000','flags=0x0000000000000000',1)
        if fault=='attr':s=s.replace('flags=0x0000000041ed8010','flags=0x0000000000000000',1)
        if fault=='msg':s=s.replace('code=0x000000008007000e','code=0x000000008007000f',1)
        if fault=='selector':y['cpu']['records'][0]['cs']='CS =003b DPL=3 CS64'
        try:verify(short,y,r,s)
        except ValueError as e:print('rejected altered',fault,str(e))
        else:raise ValueError('missed '+fault)



