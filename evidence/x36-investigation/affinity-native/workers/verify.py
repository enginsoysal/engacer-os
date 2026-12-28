from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='7ac9b100cdfe3eb42d5fce45a1c271f0039d1247','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==1024,'size')
    h=struct.unpack_from('<64I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,3,0,fresh,0,127) and h[56]==1,'headers '+str(h[:12]))
    need(h[9] and h[8:14]==(1,h[9],0,1,172,1),'thread join '+str(h[8:14]))
    need(raw[64:192]==challenge,'challenge')
    main=struct.unpack_from('<I',raw,260)[0]
    need(main and main!=h[9],'same thread')
    for i,err in enumerate([0,6,87,87,998,998,0,0]):
        r=raw[256+96*i:352+96*i]
        current,tid,a,ok,last,b=struct.unpack_from('<6I',r)
        need(current and tid==(h[9] if i==6 else main),'thread identity')
        need((a,b)==(0,0),f'APIC ID {i} {a} {b}')
        need(ok==int(not err) and (not err or err==last),f'query {i} ok={ok} last={last}')
        expected=[(1<<bits)-1-101*j for j in range(6)]
        if not err:expected[1]=expected[4]=1
        got=struct.unpack_from('<6'+('I' if bits==32 else 'Q'),r,32)
        need(got==tuple(expected),f'query {i} guards/masks {got} expected {expected}')
    return pid
def cpu(key,x):
    bits=int(key[-2:])
    cpus=x['cpus']
    need(sorted((v['cpu-index'],v['apic']) for v in cpus)==[(0,0),(1,1)],'vCPU topology')
    code=(w/key/'headers.log').read_text()
    ip=sum(int(re.search(k+r': (0x[0-9A-Fa-f]+)',code)[1],16) for k in ('AddressOfEntryPoint','ImageBase'))
    rows=read(key+'/cpu.json')['records']
    need(len(rows)==2 and all(r['cpl']==3 and int(r['ip'],16)==ip and 'DPL=3 CS'+str(bits) in r['cs'] for r in rows),'guest entry mode '+str(rows))
def report(bits,raw,fresh):
    a=one(bits,raw,0)
    b=one(bits,fresh,1)
    need(a!=b,'PID reuse')
    return a,b
def validate(key):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    fixtures=read(key+'/fixtures.json')
    case=fixtures['affprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/affprobe.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-affprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/affprobe.exe']['sha256']==case['files']['affprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-affprobe','install-affprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in [0,2,3,4,5,6,7,8,9,10,11,12,13,16,56]]+[256+96*i+j for i in range(8) for j in (4,8,12,20,32,36,40,44,48,52)]+[272+96*i for i in (1,2,3,4,5)]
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
    print(key,'processes',pids,'affinity',len(spots),'altered reports rejected, no 1117 indication')
for k in ['aff32','aff64']:validate(k)












