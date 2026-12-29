from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='a5f95cdbfccfead7aba07344a56d731716e045be','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==768+3*672,'size')
    h=struct.unpack_from('<192I',raw)
    pid=h[1]
    need(pid,'process')
    def at(i,*want):
        need(h[i:i+len(want)]==want,f'{bits} second={fresh} field {i} expected {want} got {h[i:i+len(want)]}')
    at(0,bits,pid,fresh,1,127,0x800401f0,1,0,0x80004002,1)
    at(10,0,0,1,0,1,3,2,1,0x80004002,1)
    at(20,*([0]*8),0x80004001,0x80004001,0,0,0x800401f0,1,*([0]*6))
    home='C:\\Users\\Owner'
    docs=home+'\\Documents'
    paths=[(docs+'\\challenge.bin','QA target \u00c9',docs,'--left one'),(docs+'\\mirror.bin','QA peer \u00f6',home+'\\Downloads','--right two')]
    for j in range(3):
        at(40+8*j,0,0,0,0,1,1,128,1)
        off=768+j*672
        idx=fresh^(j&1)
        for k,text in enumerate(paths[idx]):
            offset=off+136*k
            need(struct.unpack_from('<I',raw,offset)[0]==0x311a7618 and struct.unpack_from('<I',raw,offset+132)[0]==0x81b3ff14,'bounds')
            expected=(text+'\0').encode('utf-16le')
            value=raw[offset+4:offset+4+len(expected)]
            need(value==expected,f'object {j} field {k} expected {text} got {value}')
        need(raw[off+544:off+672]==(bytes(x^0xbd for x in challenge) if idx else challenge),'target content')
    for j in range(40):at(64+j*3,0,1,0)
    at(184,*([0]*8))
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
    case=fixtures['linksqa']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/linksqa.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-linksqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/linksqa.exe']['sha256']==case['files']['linksqa.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-linksqa','install-linksqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    total=0
    for other,src in ((False,raw),(True,fresh)):
        offsets=[4*i for i in range(192) if i!=1]
        for j in range(3):
            off=768+672*j
            offsets.extend(off+k*136+t for k in range(4) for t in (0,4,132))
            offsets.extend((off+544,off+671))
        for i in offsets:
            altered=bytearray(src)
            altered[i]^=1
            try:report(bits,raw,altered) if other else report(bits,altered,fresh)
            except ValueError:total+=1
            else:raise ValueError('accepted changed byte '+str(i))
    other=docs+'mirror.bin'
    for stage in (x['before'],x['boot1-begin'],x['install-linksqa']['disk']):
        need(other not in stage['files'],'stale target')
    mirror=bytes(x^0xbd for x in challenge)
    for stage in (x['run']['disk'],x['fresh']['disk'],x['boot1-end']):
        record=stage['hashes'][other]
        need(bytes.fromhex(record['hex'])==mirror and record['sha256']==sha(mirror),'independent target')
    cpu(key,x)
    import copy
    fake=copy.deepcopy(x)
    fake['cpus'][0]['apic']=1
    try:cpu(key,fake)
    except ValueError:pass
    else:raise ValueError('accepted false APIC')
    print(key,'false topology rejected')
    print(key,'processes',pids,'IShellLinkW checks',total,'altered reports rejected, no 1117 indication')
for k in ['act32','act64']:
    validate(k)





