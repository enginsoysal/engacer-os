from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='341f8be89e6eac0396e39de073e5296700df8695','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==1024,'size')
    h=struct.unpack('<256I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,1,0,fresh,0,127) and h[56]==1,'headers '+str(h[:12]))
    need(raw[64:192]==challenge,'challenge')
    touch=lambda n:sum(challenge[i%128]^i for i in range(n))
    need(h[8:14]==(0,87,touch(256),touch(3),1,1),'touch, release or NULL '+str(h[8:14]))
    guard=0xabc38b1d
    records=[]
    for i in range(7):
        r=h[64+24*i:88+24*i]
        need(r[2:4]+r[20:24]==(guard,)*6,'guards')
        if i<2:
            need(r[:2]==(0,87) and r[4:20]==(63+2*i,)+(guard,)*15,'invalid size')
            continue
        need(r[0]==1,'query')
        size,load,total,avail,commit,free,vm,unused,ext=struct.unpack_from('<II7Q',raw,4*(68+24*i))
        need(size==64 and 0<avail<=total<=512*1024**2 and 0<unused<=vm and ext==0,'size or envelope')
        need(load==(total-avail)*100//total and (commit,free)==(total,avail),'load or no page file')
        records.append((total,avail,vm,unused))
    need(len({(v[0],v[2]) for v in records})==1,'fixed totals')
    need(records[0][1]-records[1][1]>=1048576 and records[1][1]-records[2][1]>=12288 and records[3][1]-records[2][1]>=12288 and records[4][1]-records[3][1]>=1048576,'physical consumption and return in quiet guest')
    delta=[records[0][3]-r[3] for r in records]
    need(delta==[0,1048576,1048576+(65536 if bits==32 else 12288),1048576,0],'virtual changes '+str(delta))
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
    case=fixtures['mexprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/mexprobe.msi'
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
    for block in (raw,fresh):
        print('physical available, virtual available:',[(struct.unpack_from('<Q',block,4*(68+24*i)+16)[0],struct.unpack_from('<Q',block,4*(68+24*i)+48)[0]) for i in range(2,7)])
    actual={}
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-mexprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/mexprobe.exe']['sha256']==case['files']['mexprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-mexprobe','install-mexprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in [0,*range(2,14),16,56]+[64+n*24+k for n in range(7) for k in range(24) if k!=1 or n<2]]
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
    print(key,'processes',pids,'memory reports',len(spots),'altered reports rejected, no 1117 indication')
for k in ['mex32','mex64']:
    validate(k)


