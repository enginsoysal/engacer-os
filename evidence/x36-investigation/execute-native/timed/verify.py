from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='ad782328f3b394ff2f8435124bddf22750838963','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def param(i):return 'q'+str(i)+challenge[i*16:i*16+16].hex()
def code(i):return 0x3410+ord(param(i)[2])+ord(str(i))*256
def child(i,b,pids):
    need(len(b)==1560,'child report length')
    pid,status=struct.unpack_from('<II',b)
    need(pid and pid not in pids and status==code(i),'child PID and exit')
    path=b[8:528].decode('utf-16le').rstrip('\0')
    cmd=b[528:1552].decode('utf-16le').rstrip('\0')
    need(path.lower().endswith('\\peer.exe') and path[1:3]==':\\','absolute child module '+repr(path))
    need(cmd.split(' ')[-1]==param(i),'parameter '+repr(cmd))
    return pid
def one(bits,raw,fresh):
    need(len(raw)==320,'size')
    h=struct.unpack_from('<80I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,fresh,1,127,0,0,0),'headers '+str(h[:8]))
    def at(i,*want):
        need(h[i:i+len(want)]==want,f'{bits} second={fresh} field {i} expected {want} got {h[i:i+len(want)]}')
    for j,e in enumerate((87,50,2)):
        at(8+j*10,0,e,0,0,0,0,0,0,0,0)
    at(38,1,0,1,1,0,1,code(fresh*2),1,0,6)
    at(48,1,0,1,0,0,0,0,0,0,0)
    at(58,0,0,0,1,1,0)
    need(0<h[64]<=h[66]<=h[68]<=h[71]<=h[72]<=h[65]<=h[73],'clock sequence '+repr(h[64:]))
    if h[67]==258:
        need(h[68]-h[66]>=10000 and h[70] in (259,code(fresh*2)),'early timeout or bad exit '+repr(h[64:]))
    else:need(h[67]==0 and h[70]==code(fresh*2),'bad first wait')
    need(h[69]==1 and h[71]-h[66]<120000,'bounded wait')
    return pid
def cpu(key,x):
    bits=int(key[-2:])
    cpus=x['cpus']
    need(sorted((v['cpu-index'],v['apic']) for v in cpus)==[(0,0),(1,1)],'vCPU topology')
    code=(w/Path(key).name/'headers.log').read_text()
    ip=sum(int(re.search(k+r': (0x[0-9A-Fa-f]+)',code)[1],16) for k in ('AddressOfEntryPoint','ImageBase'))
    rows=read(key+'/cpu.json')['records']
    need(len(rows)>=2 and all(r['cpl']==3 and int(r['ip'],16)==ip and 'DPL=3 CS'+str(bits) in r['cs'] for r in rows),'guest entry mode '+str(rows))
def report(bits,raw,fresh):
    a=one(bits,raw,0)
    b=one(bits,fresh,1)
    need(a!=b,'PID reuse')
    return a,b
def validate(key):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    fixtures=read(Path(key).name+'/fixtures.json')
    case=fixtures['runpeer']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/runpeer.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-runpeer']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/peer.exe']['sha256']==case['files']['peer.exe'],'actual child PE')
            need(hashes[target+'/runpeer.exe']['sha256']==case['files']['runpeer.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-runpeer','install-runpeer','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    need(log.count('M142_CHILD_EXIT pid=')==4,'unexpected child')
    seen=list(pids)
    for i in range(4):
        path=docs+'peer'+str(i)+'.bin'
        for stage in [x['before'],x['boot1-begin'],x['install-runpeer']['disk']]:
            need(path not in stage['files'],'stale output')
        need((path in x['run']['disk']['files'])==(i<2),'child timing')
        f=x['boot1-end']['hashes'][path]
        for stage in ([x['run']['disk']] if i<2 else [])+[x['fresh']['disk']]:
            need(stage['hashes'][path]==f,'persisted child bytes')
        result=bytes.fromhex(f['hex'])
        need(f['sha256']==sha(result),'child SHA')
        t=struct.unpack_from('<80I',fresh if i>=2 else raw)
        enter,write=struct.unpack_from('<II',result,1552)
        need(t[64+i%2]<=enter<=write,'child clock '+str((i,t[64:],enter,write)))
        if not i%2:
            need(write<=t[71],'wait before child write')
            print(key,'child',i,'first wait',t[67],'exit query',t[70],'wait ms',t[68]-t[66],'total ms',t[71]-t[66],'entry vs wait start ms',enter-t[66],'write vs wait start ms',write-t[66])
        seen.append(child(i,result,seen))
        need(log.count(f'M142_CHILD_EXIT pid=0x{seen[-1]:016x} code=0x{code(i):016x}')==1,'kernel child exit')
        for off in (4,528+len(result[528:1552].decode('utf-16le').rstrip('\0'))*2-2):
            bad=bytearray(result);bad[off]^=1
            try:child(i,bad,seen[:-1])
            except ValueError:pass
            else:raise ValueError('accepted corrupted child report')
    total=0
    for other,src in ((False,raw),(True,fresh)):
        for i in set(range(64))-{1}:
            altered=bytearray(src)
            altered[4*i]^=1
            try:report(bits,raw,altered) if other else report(bits,altered,fresh)
            except ValueError:total+=1
            else:raise ValueError('accepted changed field '+str(i))
    print(key,'all process IDs',seen,'8 altered child reports rejected')
    cpu(key,x)
    import copy
    fake=copy.deepcopy(x)
    fake['cpus'][0]['apic']=1
    try:cpu(key,fake)
    except ValueError:pass
    else:raise ValueError('accepted false APIC')
    print(key,'false topology rejected')
    print(key,'processes',pids,'ShellExecuteExW checks',total,'altered reports rejected, no 1117 indication')
for k in ['exe32','exe64']:
    validate(k)





