from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='72854af18b798847e315aa98f6ccb89b4c78eee4','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==640,'size')
    h=struct.unpack_from('<160I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,1,0,fresh,0,127) and h[56]==0,'headers '+str(h[:12]))
    need(raw[64:192]==challenge,'challenge')
    q=lambda i:h[i]|(h[i+1]<<32)
    obj,info,base=q(10),q(12),q(14)
    header=(w/f'throw{bits}'/'headers.log').read_text()
    image=int(re.search(r'ImageBase: (0x[0-9A-Fa-f]+)',header)[1],16)
    size=int(re.search(r'SizeOfImage: ([0-9]+)',header)[1])
    need(base==image and base<=info<base+size and obj,'PE and arguments')
    need(h[48]==h[16]^fresh and h[49]==0 and h[50],'compiler words')
    offset=h[50]-base if bits==32 else h[50]
    need(0<offset<size,'metadata array')
    if fresh:
        need(not any(h[8:10]+h[64:]),'unhandled')
        return pid
    need(h[8:10]==(1,1) and h[64:69]==(0xe06d7363,1,0,1,3 if bits==32 else 4),'record '+str(h[64:69]))
    need((q(69),q(71),q(73),q(75))==(0x19930520,obj,info,base if bits==64 else 0),'arguments')
    need(h[100:103]==h[48:51],'object and metadata')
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
    case=fixtures['throwprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/throwprobe.msi'
    target='/Applications/Windows/'+case['product']
    path=docs+'report.bin'
    log=(w/key/'boot1.log').read_text()
    need(x['build']==stamp['build'] and 'ENGINE_OS_KERNEL_ENTRY build='+stamp['build'] in log,'build')
    need(x['runtime']==stamp['runtime'] and len(x['runtime'])==3,'runtime')
    need(x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk'],'clone')
    need(not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',log,re.I),'guest health')
    need(case['arch']==('Intel;1033' if bits==32 else 'x64;1033'),'installer architecture')
    need(target not in x['before']['files'],'clean')
    need(sha(challenge)==fixtures['challenge'],'seed')
    raw=(w/key/'report.bin').read_bytes()
    fresh=(w/key/'restart.bin').read_bytes()
    pids=report(bits,raw,fresh)
    actual={}
    need(re.findall('M8_JOB_FAILED code=0x([0-9a-f]+)',log)==['00000000e06d7363']*2,'job codes')
    compiler=(w/key/'compiler.log').read_text()
    need('_TI1I' in compiler and ('calll' if bits==32 else 'callq') in compiler and ('IMAGE_REL_I386_REL32\t__CxxThrowException@8' if bits==32 else 'IMAGE_REL_AMD64_REL32\t_CxxThrowException') in compiler,'generated call')
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-throwprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/throwprobe.exe']['sha256']==case['files']['throwprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')

    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x00000000e06d7363' in log,'process exit')
    for stage in ['review-throwprobe','install-throwprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in [0,*range(2,17),48,49,50,56,*range(64,77),100,101,102]]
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
    print(key,'processes',pids,'C++ throw dispatch',len(spots),'altered reports rejected, no 1117 indication')
for k in ['throw32','throw64']:
    validate(k)






















