from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='a3fc7ac30f8f8bb72fcbbf10ef1a2dd39ed13fdf','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
x86,x64=read('host-exports.json')
need(x86['machine']=='0x14c' and x86['adjust_fdiv']==[['272','0xBEB4C']] and x86['total']==1440,'reference x86')
need(x64['machine']=='0x8664' and not x64['adjust_fdiv'] and x64['total']==1330,'reference x64')
def one(bits,raw,fresh):
    import math
    need(len(raw)==640,'size')
    h=struct.unpack('<160I',raw)
    pid=h[1]
    need(pid and h[:4]==(bits,pid,1,int(bits==32)) and h[5:8]==(fresh,0,127) and h[56]==1,'headers '+str(h[:12]))
    need(raw[64:192]==challenge,'challenge')
    need(h[10]==1,'stable lookup')
    if bits==32:
        word=int.from_bytes(challenge[4*fresh:4*fresh+4],'little')|0x80000000
        need(h[8]==0 and h[9]==word and h[12]==word and h[13]==word^0xabcdef01,'actual writable slot and fresh initialization')
    else:
        need(h[4]==h[11]==127 and not any(h[i] for i in [8,9,12,13]),'x64 must not export i386 datum')
    for i,(n,d) in enumerate([(4195835,3145727),(challenge[fresh]+300,7),(4195835,3145727)]):
        q,delta=struct.unpack_from('<dd',raw,256+16*i)
        need(q==n/d and math.isfinite(delta) and abs(delta)<1e-8,'x87 division and residual '+str((q,delta)))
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
    case=fixtures['fdvprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/fdvprobe.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-fdvprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/fdvprobe.exe']['sha256']==case['files']['fdvprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-fdvprobe','install-fdvprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in [0,2,3,5,6,7,8,9,10,12,13,16,56,64,68,72]+([4,11] if bits==64 else [])]+[271,287,303]
    for spot in spots:
        altered=bytearray(raw)
        altered[spot]^=0x40 if spot in [271,287,303] else 1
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
    print(key,'processes',pids,'x87 division and CRT data',len(spots),'altered reports rejected, no 1117 indication')
for k in ['fdv32','fdv64']:
    validate(k)

