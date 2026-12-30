from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['profile']=='distros/engacer-m14-api10.json','profile input')
need(stamp['source']=='ee352e8ae50a59dafee89594021df8552d4d5f3c','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def code(j):
    return [0x14300000+challenge[30+j],0x41300000+challenge[30+j],0x26120000+challenge[j]][j%3]
def one(bits,raw,fresh):
    h=list(struct.unpack('<128I',raw))
    need(h[1]>0,'parent')
    exp=[0]*128
    exp[:12]=[bits,h[1],fresh,1,1,127,0,6,1,0,5,1]
    ids=[h[1]]
    for i in range(3):
        j=3*fresh+i
        a=16+36*i
        pid=h[a+2]
        need(pid>h[1] and pid not in ids,'child pid')
        ids.append(pid)
        exp[a:a+9]=[1,0,pid,1,1,bits,pid,j,challenge[30+j]]
        if i!=1:exp[a+9:a+16]=[1,0,5,258,1,1,259]
        exp[a+16]=int(i==0)
        exp[a+18:a+29]=[0,1,code(j),0,5,1,code(j),1,1,0,6]
    wrong=[(i,e,x) for i,(e,x) in enumerate(zip(exp,h)) if e!=x]
    need(not wrong,f'{bits}/{fresh} field expected actual {wrong}')
    return h[1]
def chain(bits,pair,log,index,disk):
    rows=[]
    for run,src in enumerate(pair):
        h=struct.unpack('<128I',src)
        for i in range(3):
            j=run*3+i
            pid=h[18+36*i]
            rows.append((h[1],pid,code(j)))
            ready='/Users/Owner/Documents/life%d.dat'%j
            late='/Users/Owner/Documents/late%d.dat'%j
            def check(path,content,exists):
                need((path in disk)==exists,'timing or unexpected follow-up '+path)
                if exists:need(disk[path]['size']==len(content) and disk[path]['sha256']==sha(content),'incorrect guest data '+path)
            check(ready,struct.pack('<4I',bits,pid,j,challenge[30+j]),index>=3+run)
            check(late,challenge[j:j+64],i==2 and index>=3+run)
    machine='i386' if bits==32 else 'amd64'
    events=re.findall('W8_PROCESS_CREATE parent=0x([0-9a-f]+) child=0x([0-9a-f]+) machine=(\\w+)|M142_CHILD_EXIT pid=0x([0-9a-f]+) code=0x([0-9a-f]+)',log)
    expected=[]
    for parent,pid,exitcode in rows:
        expected.append((f'{parent:016x}',f'{pid:016x}',machine,'',''))
        expected.append(('','','',f'{pid:016x}',f'{exitcode:016x}'))
    need(events==expected,'child creation and exit '+repr(events))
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
    case=fixtures['lifqa']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/lifqa.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-lifqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        chain(bits,(raw,fresh),log,index,hashes)
        if index>=2:need(hashes[target+'/child.exe']['sha256']==case['files']['child.exe']!=case['files']['lifqa.exe'],'actual child PE')
        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/lifqa.exe']['sha256']==case['files']['lifqa.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-lifqa','install-lifqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    imports=(w/key/'headers.log').read_text()
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and 'Symbol: InitCommonControls (' not in imports,'ordinal-only import')
    total=0
    disk=x['boot1-end']['hashes']
    for other,src in ((False,raw),(True,fresh)):
        for i in range(128):
            altered=bytearray(src)
            altered[4*i]^=1
            try:
                pair=(raw,altered) if other else (altered,fresh)
                report(bits,*pair)
                chain(bits,pair,log,5,disk)
            except ValueError:total+=1
            else:raise ValueError('accepted changed field '+str(i))
    import copy
    for j in range(6):
        path='/Users/Owner/Documents/late%d.dat'%j
        fake=copy.deepcopy(disk)
        if path in fake:del fake[path]
        else:fake[path]={'size':64,'sha256':sha(challenge[j:j+64])}
        try:chain(bits,(raw,fresh),log,5,fake)
        except ValueError:total+=1
        else:raise ValueError('accepted altered continuation')
    try:chain(bits,(raw,fresh),log.replace('M142_CHILD_EXIT','OMITTED',1),5,disk)
    except ValueError:total+=1
    else:raise ValueError('accepted absent child exit')
    cpu(key,x)
    import copy
    fake=copy.deepcopy(x)
    fake['cpus'][0]['apic']=1
    try:cpu(key,fake)
    except ValueError:pass
    else:raise ValueError('accepted false APIC')
    print(key,'false topology rejected')
    print(key,'processes',pids,'lifecycle checks',total,'altered reports rejected, no 1117 indication')
for k in ['lif32','lif64']:
    validate(k)






builder=(Path(__file__).parent/'diagmodule36.py').read_bytes()
manifest=json.loads((Path(__file__).parent/'native.json').read_bytes())
if hashlib.sha256(builder).hexdigest()!='4b156c8c6b3579603652a7a915cd303ae73151958ed744e264b17b6f0f72053f' or hashlib.sha256(builder.replace(b'\n',b'\r\n')).hexdigest()!=manifest['builder_sha256']:
    raise ValueError('developer builder')
