from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='7056154fc11d7c05cc9cea47a4458144a311ce78','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==640,'size')
    h=struct.unpack('<160I',raw)
    pid=h[1]
    need(pid and h[:7]==(bits,pid,1,int(bits==32),0,fresh,1) and h[56]==1,'headers '+str(h[:12]))
    need(raw[64:192]==challenge,'challenge')
    code=0xe1440000|(h[16+fresh]&65535)
    ref=read('host.json')
    need(h[8:14]==(2 if bits==32 else 1,1,code^0x8000,1,1,1),'restored dispatch '+str(h[8:14]))
    if bits==64:
        need([h[3],h[7]]==ref['x64']==[0,127] and not any(h[64:]),'x64 absent')
        return pid
    t=h[64:112]
    for j in (0,16):
        x=t[j:j+16]
        fields=[x[4]-x[0],x[5]-x[0],x[7]-x[0],x[8]==x[2],x[9]==x[3],x[10],x[11]==x[1],x[6]==x[12]]
        need(fields==ref['x86']['frames'][j//16]==[-16,-4,-16,True,True,4294967295,True,True],'frame '+str(j)+' '+str(fields))
    need(t[16:19]==(t[4],t[5],t[7]) and ref['x86']['nested'],'inner chain')
    need(t[32:35]==t[16:19] and t[36:39]==t[:3] and ref['x86']['restored'],'restoration')
    need(t[40]==21 and h[112:120]==(1,code,t[7],1,1,code,t[23],1),'actual handlers '+str(h[112:120]))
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
    case=fixtures['prgprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/prgprobe.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-prgprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/prgprobe.exe']['sha256']==case['files']['prgprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-prgprobe','install-prgprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in [0,*range(2,7),*range(8,14),16,56]+([7,64,100] if bits==64 else [*range(64,77),*range(80,93),96,97,98,100,101,102,104,*range(112,120)])]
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
    print(key,'processes',pids,'nested EH registration',len(spots),'altered reports rejected, no 1117 indication')
for k in ['prg32','prg64']:
    validate(k)

