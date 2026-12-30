from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['profile']=='distros/engacer-m14-api10.json','profile input')
need(stamp['source']=='88c2062255dfd6210aec45f3db22612989c70e1f','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def oracle(bits,pid,fresh):
    key='vri'+str(bits)
    data=read(key+'/windows.json')
    need(read(key+'/fixtures.json')['vriqa']['files']['vriqa.exe']==data['sha256'],'Windows checked different PE')
    need(data['windows_capacity']==2*data['raw']+4,'size convention')
    need(bytes.fromhex(data['product']).decode('utf-16le')=='Caf\u00e9 \u03a9 Kit '+str(bits)+'\x00','Unicode input')
    need(bytes.fromhex(data['version']).decode('utf-16le')=='.'.join(map(str,challenge[bits:bits+4]))+'\x00','version input')
    exp=[0]*320
    exp[:12]=[bits,pid,fresh,0,5 if bits==32 else 126,0,1,0,1,1,1,127]
    exp[20:26]=[data['raw'],0,0,1,173,data['raw']]
    for index,name in enumerate(['root','translation','version','product']):
        off=32+24*index
        value=bytes.fromhex(data[name])
        exp[off:off+4]=[1,0,len(value)//(2 if index>=2 else 1),1]
        exp[off+4:off+24]=struct.unpack('<20I',value.ljust(80,b'\0'))
    exp[129]=1814
    exp[153]=13
    host=read('bounded.json')[0]
    need(host['capacity']==8 and host['error']==122 and host['result']==0,'host bounded reference')
    exp[176:183]=[0,87,0,241,0x44444444,0x44444444,122]
    block=bytes.fromhex(data['raw_hex'])
    need(sha(block)==data['resource_sha256'] and len(block)==data['raw'],'resource bytes')
    exp[208:320]=struct.unpack('<112I',block.ljust(448,bytes([0])))
    for i,err in enumerate([1812,13,2]):
        at=184+i*8
        exp[at:at+6]=[0,err,0,0,err,187]
    return exp
def one(bits,raw,fresh):
    need(len(raw)==1280,'size')
    h=struct.unpack('<320I',raw)
    pid=h[1]
    need(pid,'PID')
    exp=oracle(bits,pid,fresh)
    wrong=[(i,e,x) for i,(e,x) in enumerate(zip(exp,h)) if e!=x]
    need(not wrong,f'{bits}/{fresh} field expected actual {wrong}')
    return pid
def cpu(key,x):
    bits=int(key[-2:])
    cpus=x['cpus']
    need(sorted((v['cpu-index'],v['apic']) for v in cpus)==[(0,0),(1,1)],'vCPU topology')
    code=(w/Path(key).name/'headers.log').read_text()
    ip=sum(int(re.search(k+r': (0x[0-9A-Fa-f]+)',code)[1],16) for k in ('AddressOfEntryPoint','ImageBase'))
    rows=read(key+'/cpu.json')['records']
    want={ip}
    if bits==32:
        blob=x['controls']
        from exports_check import checked
        want.update(checked(blob))
    need(all(r['cpl']==3 and int(r['ip'],16) in want and 'DPL=3 CS'+str(bits) in r['cs'] for r in rows),'guest entry mode')
    visits={hex(v):sum(int(r['ip'],16)==v for r in rows) for v in want}
    need(min(visits.values())>=2,'missing user-mode entry '+repr(visits))
    print(key,'CPL3 entry samples',visits)
def report(bits,raw,fresh):
    a=one(bits,raw,0)
    b=one(bits,fresh,1)
    need(a!=b,'PID reuse')
    return a,b
def validate(key):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    fixtures=read(Path(key).name+'/fixtures.json')
    case=fixtures['vriqa']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/vriqa.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-vriqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        if index>=2:
            for name in ['plain.exe','bad.exe']:need(hashes[target+'/'+name]['sha256']==case['files'][name],'actual '+name)
        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/vriqa.exe']['sha256']==case['files']['vriqa.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-vriqa','install-vriqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    imports=(w/key/'headers.log').read_text()
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and 'Symbol: InitCommonControls (' not in imports,'ordinal-only import')
    total=0
    for other,src in ((False,raw),(True,fresh)):
        for i in set(range(320))-{1}:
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
    print(key,'processes',pids,'version data checks',total,'altered reports rejected, no 1117 indication')
for k in ['vri32']:
    validate(k)






