from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='8a2e64e2958d08474cf289992e8bf4968dab6443','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==1280,'size')
    h=struct.unpack_from('<320I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,1,0,fresh,0,127) and h[56]==1,'headers '+str(h[:12]))
    need(raw[64:192]==challenge,'challenge')
    def at(i,*want):
        need(h[i:i+len(want)]==want,f'{bits} second={fresh} field {i} expected {want} got {h[i:i+len(want)]}')
    def descriptor(i,mask):
        size=68 if mask else 20
        at(i,0,size,122,1,size,0x80040001,0,0,0,20 if mask else 0)
        if mask:
            at(i+10,0x300002,2,0x140001,mask,0x101,0x1000000,0,0x140000,0x10000000,0x101,0x1000000,0)
    if not fresh:at(8,1,1,128,0,0,32,1)
    else:
        descriptor(256,6)
        at(278,0,5,1)
    at(48,1,1)
    at(51,0,0,5,1)
    at(57,0,5,1)
    descriptor(62,6)
    at(84,1,1,128,0,1,0,1336,0,1338,0,50,0,5,1,1)
    at(100,0,0,5,1)
    need(not any(h[104:136]),'read leaked input')
    at(136,0,5,1)
    descriptor(140,1)
    at(162,1)
    at(164,0,5,0,5)
    descriptor(168,7)
    at(190,1)
    descriptor(192,0)
    at(214,1,1,128,0,1)
    need(raw[880:1008]==challenge,'restored content')
    if not fresh:at(252,1)
    else:at(284,1,1,128,0,1)
    if not fresh:at(289,1,1,4080,1,1,0,5,1,31,0,0,8,1,1,4080,0,0,8,1)
    else:at(308,0,5,1,1,1,4080,1,128+sum(c!=0 for c in challenge))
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
    case=fixtures['daclprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/daclprobe.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-daclprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/daclprobe.exe']['sha256']==case['files']['daclprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-daclprobe','install-daclprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    for index,key2 in enumerate(('run','fresh','boot1-end')):
        snapshot=x[key2]['disk'] if index<2 else x[key2]
        masked=bytes(c^0xad for c in challenge)
        wanted={docs+'object.bin':2,docs+'page.bin':1} if not index else {}
        need(snapshot['denied']==wanted,'wrong durable mask')
        extent=bytearray(challenge[i%128]^((i//128)*11&255) for i in range(4080))
        on_disk=snapshot['hashes'][docs+'page.bin']
        need(on_disk['size']==4080 and bytes.fromhex(on_disk['hex'])==extent and on_disk['sha256']==sha(extent),'extended file contents')
        for path,expected in [(docs+'object.bin',challenge if not index else masked),(docs+'unrelated.bin',masked if not index else challenge)]:
            f=snapshot['hashes'][path]
            need(f['size']==128 and bytes.fromhex(f['hex'])==expected and f['sha256']==sha(expected),'independent disk bytes')
    common=[0,*range(2,8),16,47,48,49,51,52,53,54,56,57,58,59,*range(62,84),*range(84,99),*range(100,136),136,137,138,*range(140,163),*range(164,191),*range(192,202),*range(214,219),220,251]
    total=0
    for other,src,extra in ((False,raw,[*range(8,15),252,*range(289,308)]),(True,fresh,[*range(256,281),*range(284,289),*range(308,316)])):
        for i in common+extra:
            altered=bytearray(src)
            altered[4*i]^=1
            try:report(bits,raw,altered) if other else report(bits,altered,fresh)
            except ValueError:total+=1
            else:raise ValueError('accepted changed field '+str(i))
    cpu(key,x)
    import copy
    fake=copy.deepcopy(x)
    fake['cpus'][0]['apic']=1
    try:cpu(key,fake)
    except ValueError:pass
    else:raise ValueError('accepted false APIC')
    print(key,'false topology rejected')
    print(key,'processes',pids,'file restriction checks',total,'altered reports rejected, no 1117 indication')
for k in ['dac32','dac64']:
    validate(k)






print("REPRODUCED DEFECT. Both write-only changes failed with 8. This is a rejected test.")
