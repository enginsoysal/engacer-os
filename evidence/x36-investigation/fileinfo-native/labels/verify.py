from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='e15edf745e822fb95ed9184a6c12ff96fd22fdef','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    size=692 if bits==32 else 696
    stride=size+24
    count=8 if bits==32 else 7
    need(len(raw)==32+8*stride,'size')
    h=struct.unpack_from('<8I',raw)
    pid=h[1]
    need(pid and h==(bits,pid,fresh,1,127,size,stride,count),'headers '+str(h))
    name='Q\u00e9-'+challenge[fresh*4:fresh*4+4].hex()+'.bin'
    for i in range(count):
        off=32+stride*i
        ok,err,a,b=struct.unpack_from('<4I',raw,off)
        c,d=struct.unpack_from('<2I',raw,off+16+size)
        need((a,b,c,d)==(0x932621de,0x82cc3313,0x912de4a9,0x5ca4b687),'bounds')
        want=(0,0,0,0,2,87,50,50)[i]
        need((ok,err)==(int(i<4),want),f'bits {bits} fresh {fresh} case {i} status {(ok,err)} expected {want}')
        if i<4:
            for start,text in [(off+16+size-680,('challenge.bin','Documents',name,name)[i]),(off+16+size-160,'File folder' if i%2 else 'File')]:
                expected=(text+'\0').encode('utf-16le')
                seen=raw[start:start+len(expected)]
                need(seen==expected,f'case {i} expected {text} got {seen}')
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
    case=fixtures['getpath']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/getpath.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-getpath']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/getpath.exe']['sha256']==case['files']['getpath.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-getpath','install-getpath','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    total=0
    size=692 if bits==32 else 696
    count=8 if bits==32 else 7
    for other,src in ((False,raw),(True,fresh)):
        offsets=[0,8,12,16,20,24,28]
        for j in range(count):
            off=32+j*(size+24)
            offsets.extend(off+d for d in (0,4,8,12,size+16,size+20))
            if j<4:offsets.extend([off+16+size-680,off+16+size-160])
        for i in offsets:
            altered=bytearray(src)
            altered[i]^=1
            try:report(bits,raw,altered) if other else report(bits,altered,fresh)
            except ValueError:total+=1
            else:raise ValueError('accepted changed byte '+str(i))
    for stage in (x['before'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']):
        need(not any(f.startswith(docs+'Q\u00e9-') for f in stage['files']),'virtual path created')
    cpu(key,x)
    import copy
    fake=copy.deepcopy(x)
    fake['cpus'][0]['apic']=1
    try:cpu(key,fake)
    except ValueError:pass
    else:raise ValueError('accepted false APIC')
    print(key,'false topology rejected')
    print(key,'processes',pids,'SHGetFileInfoW checks',total,'altered reports rejected, no 1117 indication')
for k in ['inf32','inf64']:
    validate(k)





