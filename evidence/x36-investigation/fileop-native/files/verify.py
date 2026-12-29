from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='5689be36381985a2f4ea03f6981523481731e05a','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==640,'size')
    h=struct.unpack_from('<160I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,1,1,fresh,0,127),'headers '+str(h[:12]))
    need(raw[64:192]==challenge,'challenge')
    need(h[8:16]==(1-fresh,)*8 and h[48]==1-fresh,'initial setup '+str(h[8:16]))
    need(h[49:54]==(1,)*5 and h[56:58]==(1,1),'initial bytes and release')
    need(h[60:71]==(2,1,50,1,1,87,1,1,5,1,1),'negative controls '+str(h[60:71]))
    if fresh:
        need(h[71:74]==(0,0,2) and all(n in (2,3) for n in h[74:76]) and h[76:78]==(0xffffffff,0xffffffff),'multi-delete '+str(h[71:78]))
    need(h[78:80]==(1,1),'unrelated data')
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
    case=fixtures['opprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/opprobe.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-opprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/opprobe.exe']['sha256']==case['files']['opprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-opprobe','install-opprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    own=docs+'OwnedFop'
    need(own not in x['before']['files'],'prior directory')
    for index,key2 in enumerate(('run','fresh','boot1-end')):
        snapshot=x[key2]['disk'] if index<2 else x[key2]
        names={'control.bin','locked.bin'}
        dirs={own}
        if not index:
            names.update({'target/child/leaf.bin','target/first.bin','alpha.bin'})
            dirs.update({own+'/target',own+'/target/child'})
        need(snapshot['denied']=={own+'/locked.bin':2},'locked mask')
        wanted=dirs|{own+'/'+n for n in names}
        here={p for p in snapshot['files'] if p==own or p.startswith(own+'/')}
        need(here==wanted,'private targets '+str(here))
        for name in names:
            f=snapshot['hashes'][own+'/'+name]
            need(f['size']==128 and bytes.fromhex(f['hex'])==challenge and f['sha256']==sha(challenge),'independent content')
    total=0
    common=[0,*range(2,16),16,47,*range(48,54),56,57,*range(60,71),78,79]
    for other,src,extra in ((False,raw,[]),(True,fresh,[*range(71,78)])):
        for i in common+extra:
            altered=bytearray(src)
            altered[4*i]^=8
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
    print(key,'processes',pids,'shell operation checks',total,'altered reports rejected, no 1117 indication')
for k in ['fop32','fop64']:
    validate(k)





