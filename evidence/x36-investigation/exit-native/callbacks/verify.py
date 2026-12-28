from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='064d159fbe5ff87132fbd200492935696867242e','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,i):
    need(len(raw)==192,'size')
    h=struct.unpack('<48I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,1,h[4],i,0,127),'headers '+str(h[:12]))
    code=100+32*i+int.from_bytes(challenge[i*4:i*4+4],'little')%31
    order=[3241,32415,0,3241][i]
    need(h[4] and h[8:13]==(order,code,1,[4,5,0,4][i],int(i!=2)) and raw[64:]==challenge,'callbacks and code '+str(h[:16]))
    need(h[13:16]==((3241,3241,1) if i in (1,3) else (0,0,0)),'return and registration')
    return pid,code
def cpu(key,x):
    bits=int(key[-2:])
    cpus=x['cpus']
    need(sorted((v['cpu-index'],v['apic']) for v in cpus)==[(0,0),(1,1)],'vCPU topology')
    code=(w/Path(key).name/'headers.log').read_text()
    ip=sum(int(re.search(k+r': (0x[0-9A-Fa-f]+)',code)[1],16) for k in ('AddressOfEntryPoint','ImageBase'))
    rows=read(key+'/cpu.json')['records']
    need(len(rows)>=4 and all(r['cpl']==3 and int(r['ip'],16)==ip and 'DPL=3 CS'+str(bits) in r['cs'] for r in rows),'guest entry mode '+str(rows))
def validate(key):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    fixtures=read(Path(key).name+'/fixtures.json')
    case=fixtures['exqprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/exqprobe.msi'
    target='/Applications/Windows/'+case['product']
    path=docs+'report.bin'
    log=(w/key/'boot1.log').read_text()
    need(x['build']==stamp['build'] and 'ENGINE_OS_KERNEL_ENTRY build='+stamp['build'] in log,'build')
    need(x['runtime']==stamp['runtime'] and len(x['runtime'])==3,'runtime')
    need(x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk'],'clone')
    need(not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',log,re.I),'guest health')
    need(log.count('M8_JOB_FAILED')==4,'only expected nonzero status')
    need(case['arch']==('Intel;1033' if bits==32 else 'x64;1033'),'installer architecture')
    need(target not in x['before']['files'],'clean')
    need(sha(challenge)==fixtures['challenge'],'seed')
    raw=(w/key/'report.bin').read_bytes()
    fresh=(w/key/'restart.bin').read_bytes()
    third=(w/key/'third.bin').read_bytes()
    reports=[raw,fresh,third,(w/key/'fourth.bin').read_bytes()]
    pairs=[one(bits,b,i) for i,b in enumerate(reports)]
    pids=[p for p,c in pairs]
    need(len(set(pids))==4,'distinct processes')
    actual={}
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-exqprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['third']['disk'],x['fourth']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/exqprobe.exe']['sha256']==case['files']['exqprobe.exe'],'actual PE')
        need(docs+'returned.bin' not in disk['files'],'forbidden return marker')
        for j,name in enumerate(['report.bin','restart.bin','third.bin','fourth.bin']):
            n=docs+name
            need((n in hashes)==(index>=3+j),'report timing')
            if index>=3+j:need(hashes[n]['sha256']==sha(reports[j]) and bytes.fromhex(hashes[n]['hex'])==reports[j],'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    def exits(d,trace):
        for i,stage in enumerate(['run','fresh','third','fourth']):
            pid,code=pairs[i]
            line=f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x{code:016x}'
            chunk=trace[d[stage]['start']:d[stage]['end']]
            need(chunk.count(line)==1 and re.findall('M8_JOB_FAILED code=(0x[0-9a-f]+)',chunk)==[f'0x{code:016x}'],'process and job exit '+line)
            need(docs+'returned.bin' not in d[stage]['disk']['files'],'post marker')
    exits(x,log)
    for stage in ['review-exqprobe','install-exqprobe','run','fresh','third','fourth']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')
    import copy
    spots=[0,2,3,5,6,7,*range(8,16),16,47]
    for i,rep in enumerate(reports):
        for index in spots:
            altered=bytearray(rep)
            altered[4*index]^=1
            try:one(bits,altered,i)
            except ValueError:pass
            else:raise ValueError('accepted changed field')
        stage=['run','fresh','third','fourth'][i]
        fake=copy.deepcopy(x)
        fake[stage]['disk']['files'].append(docs+'returned.bin')
        for d,t in [(fake,log),(x,log.replace(f'M142_ROOT_EXIT pid=0x{pids[i]:016x}','X'))]:
            try:exits(d,t)
            except ValueError:pass
            else:raise ValueError('accepted post marker or missing exit')
    cpu(key,x)
    import copy
    fake=copy.deepcopy(x)
    fake['cpus'][0]['apic']=1
    try:cpu(key,fake)
    except ValueError:pass
    else:raise ValueError('accepted false APIC')
    print(key,'false topology rejected')
    print(key,'processes',pids,'termination outcomes',4*(2+len(spots)),'altered reports rejected, no 1117 indication')
for k in ['exq32','exq64']:
    validate(k)

