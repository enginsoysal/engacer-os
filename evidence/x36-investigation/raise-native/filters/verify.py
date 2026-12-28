from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='857ee3e06464db64c7e62a862de0d7feb35df5c8','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==640,'size')
    h=struct.unpack_from('<160I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,1,0,fresh,0,127) and h[56]==int(fresh<2),'headers '+str(h[:12]))
    need(raw[64:192]==challenge,'challenge')
    code=0xe0413100+fresh
    if fresh==3:
        need(not any(h[8:13]+h[64:]),'no handler')
        return pid
    need(h[8:13]==((1,1,0,0,0) if fresh==2 else (2,1,1,1,1)),'filter count and resumption '+str(h[8:13]))
    need(h[64:69]==(code,int(fresh==2),0,1,15),'record '+str(h[64:69]))
    width=bits//8
    for i in range(15):
        want=int.from_bytes(bytes(b^fresh for b in challenge[i*width:(i+1)*width]),'little')
        need((h[69+2*i]|h[70+2*i]<<32)==want,'argument '+str(i))
    if fresh<2:need(h[104:109]==(code+16,0,0,1,0),'second record')
    return pid
def cpu(key,x):
    bits=int(key[-2:])
    cpus=x['cpus']
    need(sorted((v['cpu-index'],v['apic']) for v in cpus)==[(0,0),(1,1)],'vCPU topology')
    code=(w/Path(key).name/'headers.log').read_text()
    ip=sum(int(re.search(k+r': (0x[0-9A-Fa-f]+)',code)[1],16) for k in ('AddressOfEntryPoint','ImageBase'))
    rows=read(key+'/cpu.json')['records']
    need(len(rows)>=4 and all(r['cpl']==3 and int(r['ip'],16)==ip and 'DPL=3 CS'+str(bits) in r['cs'] for r in rows),'guest entry mode '+str(rows))
def report(bits,raw,fresh):
    a=one(bits,raw,0)
    b=one(bits,fresh,1)
    need(a!=b,'PID reuse')
    return a,b
def validate(key):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    fixtures=read(Path(key).name+'/fixtures.json')
    case=fixtures['raiseprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/raiseprobe.msi'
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
    for i,stage in enumerate(('fatal','unhandled'),2):
        n=docs+stage+'.bin'
        need(n not in x['fresh' if i==2 else 'fatal']['disk']['hashes'],'output before call')
        b=bytes.fromhex(x[stage]['disk']['hashes'][n]['hex'])
        need(sha(b)==x[stage]['disk']['hashes'][n]['sha256'],'digest')
        pid=one(bits,b,i)
        altered=bytearray(b)
        altered[260 if i==2 else 32]^=1
        try:one(bits,altered,i)
        except ValueError:pass
        else:raise ValueError('accepted fake terminal packet')

        need(pid not in pids and f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x{0xe0413100+i:016x}' in log,'exit for '+stage)
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')
        need(x['boot1-end']['hashes'][n]['sha256']==sha(b),'final output')
    need(re.findall('M8_JOB_FAILED code=0x([0-9a-f]+)',log)==['00000000e0413102','00000000e0413103'],'terminal errors')
    need('M8_JOB_FAILED' not in log[:x['fresh']['end']],'unexpected job failure')
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-raiseprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/raiseprobe.exe']['sha256']==case['files']['raiseprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-raiseprobe','install-raiseprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in [0,*range(2,13),16,56,*range(64,99),*range(104,109)]]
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
    print(key,'processes',pids,'software exceptions',len(spots),'altered reports rejected, no 1117 indication')
for k in ['raise32','raise64']:
    validate(k)




















