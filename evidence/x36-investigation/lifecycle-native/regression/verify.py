from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['profile']=='distros/engacer-m14-api10.json','profile input')
need(stamp['source']=='47d9e40f97d333a305381d20f0c96b082cf7cdfe','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
windows=read('windows.json')
def oracle(bits,pid,fresh):
    exp=[0]*640
    exp[:23]=[bits,pid,fresh,1,127,1,0,1337,1,0,87,0,0,1337,0,0,1337,0,1337,0,1337,1,1]
    exp[24:42]=[0,1337,1]*6
    for k in range(4):
        rec=windows[fresh*4+k]
        authority=[5,0xfedcba987654,0xffffffffffff,0x100000000][k]
        values=[list(struct.unpack_from('<8I',challenge,32*fresh)),[0,2**32-1,0x80000000,challenge[64+fresh]],[2**32-1]*15,[17]][k]
        n=len(values)
        text='S-1-'+(str(authority) if authority<2**32 else '0x'+format(authority,'X'))+'-'+('-'.join(map(str,values)))
        data=bytes((1,n))+authority.to_bytes(6,'big')+struct.pack('<%dI'%n,*values)
        need(rec==dict(raw=data.hex(),text=text),'host Windows and independent model disagree')
        i=64+k*144
        exp[i:i+20]=[int(k!=2),1,len(data),1,1,1,n,0,87,0,122,0,1,1,0,1,1,1,1,1]
        exp[i+20:i+37]=struct.unpack('<17I',data.ljust(68,b'\0'))
        exp[i+37]=len(text)
        exp[i+38]=int(k!=2)
        exp[i+40:i+136]=struct.unpack('<96I',text.encode('utf-16le').ljust(384,b'\0'))
        exp[i+136:i+139]=[0,998,1]
    return exp
def one(bits,raw,fresh):
    need(len(raw)==2560,'size')
    h=struct.unpack('<640I',raw)
    pid=h[1]
    need(pid,'PID')
    exp=oracle(bits,pid,fresh)
    need(len(exp)==len(h),'coverage')
    wrong=[(i,e,x) for i,(e,x) in enumerate(zip(exp,h)) if e!=x]
    need(not wrong,f'{bits} second={fresh} field expected actual {wrong[:24]}')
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
    case=fixtures['sdvqa']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/sdvqa.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-sdvqa']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/sdvqa.exe']['sha256']==case['files']['sdvqa.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-sdvqa','install-sdvqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    imports=(w/key/'headers.log').read_text()
    need(re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',imports) and 'Symbol: InitCommonControls (' not in imports,'ordinal-only import')
    total=0
    for other,src in ((False,raw),(True,fresh)):
        for i in set(range(640))-{1}:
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
    print(key,'processes',pids,'SID data checks',total,'altered reports rejected, no 1117 indication')
for k in ['sdv32','sdv64']:
    validate(k)






builder=(Path(__file__).parent/'diagmodule36.py').read_bytes()
manifest=json.loads((Path(__file__).parent/'native.json').read_bytes())
if hashlib.sha256(builder).hexdigest()!='4b156c8c6b3579603652a7a915cd303ae73151958ed744e264b17b6f0f72053f' or hashlib.sha256(builder.replace(b'\n',b'\r\n')).hexdigest()!=manifest['builder_sha256']:
    raise ValueError('developer builder')
