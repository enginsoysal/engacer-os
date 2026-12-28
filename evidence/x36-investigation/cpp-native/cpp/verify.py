from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='7414fede5c802c3312dfc0a56272f9edeee330aa','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==640,'size')
    h=struct.unpack('<160I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,1,1,fresh,0,127) and h[56]==1,'headers '+str(h[:12]))
    need(raw[64:192]==challenge,'challenge')
    code=h[16+fresh]
    need(h[64:72]==(4,1,2,3,6,0,0,17),'non-throwing path')
    need(h[72:80]==(4,1,2,3,4,0,0,code),'typed catch with unwind '+str(h[72:80]))
    need(h[80:88]==(4,1,2,3,5,0,0,71),'type mismatch and catch-all '+str(h[80:88]))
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
    hdr=(w/key/'headers.log').read_text()
    imports=re.findall('Symbol: (__?Cxx[^ ]+)',hdr)
    need(sorted(imports)==sorted(['_CxxThrowException','__CxxFrameHandler' if key.startswith('leg') else '__CxxFrameHandler3']),'static imports '+str(imports))
    asm=(w/key/'compiler.s').read_text()
    need('429065506' in asm and '__CxxFrameHandler3' in asm and '_CxxThrowException' in asm,'EH3 compiler output')
    fixtures=read(Path(key).name+'/fixtures.json')
    case=fixtures['cxxprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/cxxprobe.msi'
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
    if bits==32:
        for pid in pids:
            need(log.count(f'PE32_FILTER pid=0x{pid:016x} code=0x00000000e06d7363')==2,'throw dispatch')
    else:
        print(key,'DIFFERENCE: x64 guest aliases handler addresses. Windows x64 does not.')
    actual={}
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-cxxprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/cxxprobe.exe']['sha256']==case['files']['cxxprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-cxxprobe','install-cxxprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in [0,*range(2,8),16,56,*range(64,88)]]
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
    print(key,'processes',pids,'compiler C++ catch paths',len(spots),'altered reports rejected, no 1117 indication')
host=read('host.json')
need(host['x86']==dict(exit_code='0xe06d7363',output_bytes=0),'failed i386 host comparison')
need(host['x64']==[4,1,2,3,6,0,0,17,4,1,2,3,4,0,0,16281,4,1,2,3,5,0,0,71,1,1,0],'host x64 observation')
print('Windows i386 standalone host reference FAILED with 0xe06d7363. No equivalence claimed.')
for k in ['cxx32','cxx64','leg32','leg64']:
    validate(k)

