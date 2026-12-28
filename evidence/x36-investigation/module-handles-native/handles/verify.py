from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='93507dbfa6c0675a21972cbaa0b9dd337a5ba35a','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==768,'size')
    h=struct.unpack_from('<6I',raw)
    pid=h[1]
    need(raw[96:224]==challenge,'challenge contents')
    need(h==(bits,pid,fresh,pid,0x638d2501,1) and pid,'provider return or release '+str(h))
    slots=[struct.unpack_from('<QI',raw,256+16*i) for i in range(24)]
    exe,kernel,dll=[slots[i][0] for i in (0,7,9)]
    need(0<min(exe,kernel,dll) and max(exe,kernel,dll)<2**bits and len(set([exe,kernel,dll]))==3,'distinct handles '+str(slots))
    for value,indices in [(exe,[1,2,3,4,22,23]),(kernel,[8,20]),(dll,[10,11,12,13,14,15])]:
        for idx in indices:need(slots[idx][0]==value,f'lookup {idx}, got {slots[idx]}, wanted {value}')
    for idx in [5,6,16,17,18,19,21]:
        need(slots[idx]==(0,126),f'negative {idx}: {slots[idx]}')
    return pid
def report(bits,raw,fresh):
    a=one(bits,raw,0)
    b=one(bits,fresh,1)
    need(a!=b,'PID reuse')
    return a,b
def validate(key):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    fixtures=read(key+'/fixtures.json')
    case=fixtures['mhdprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/mhdprobe.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-mhdprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']
        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/mhdprobe.exe']['sha256']==case['files']['mhdprobe.exe'],'actual PE')
            need(hashes[target+'/marker.dll']['sha256']==case['files']['marker.dll'],'actual DLL')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-mhdprobe','install-mhdprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[0,4,8,12,16,20,96]+[256+16*i+off for i in range(24) for off in [0,4]]+[264+16*i for i in [5,6,16,17,18,19,21]]
    for spot in spots:
        altered=bytearray(raw)
        altered[spot]^=1
        try:report(bits,altered,fresh)
        except ValueError:pass
        else:raise ValueError('accepted changed byte '+str(spot))
    print(key,'processes',pids,'44 A/W module handle calls',len(spots),'altered reports rejected, no 1117 indication')
for k in ['mhd32','mhd64']:validate(k)


