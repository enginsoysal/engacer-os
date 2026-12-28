from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='703aea436e56c3874a9e9498ea66ec3433094c18','source')
challenge=(w/'challenge.bin').read_bytes()
seeds=struct.unpack('<8I',challenge)
def report(bits,raw):
    need(len(raw)==1328,'bytes')
    words=struct.unpack('<332I',raw)
    pid,owner=words[1:3]
    need(pid and owner and words[:12]==(bits,pid,owner,24 if bits==32 else 40,127,0,127,0,87,8,1,1328),'header')
    tids=[]
    for i,seed in enumerate(seeds):
        r=words[12+i*40:52+i*40]
        spin=0 if i%3==0 else (seed&127)+1
        child=r[6]
        need(child and child!=owner and child not in tids,'unique thread')
        tids.append(child)
        expected=[i,2 if i%3==0 else 1,0,spin,1,child,child,0,owner,2,4,0,258,r[13],1,259,owner,2,1,258,owner,1,2,3,child,1,seed^0xa193c2d7,0,1,0x800+(seed&0x3ff),(((seed^0xa193c2d7)+0x64086)&0xffffffff)^seed,0,0,0x19ab4407,0xb83a7891,1,259,1,1,1]
        for j,(a,b) in enumerate(zip(r,expected)):need(a==b,f'{bits}-bit round {i} field {j}: got {a} expected {b}')
        need(0<r[13]<10000,'elapsed')
    return pid,owner,tids
def validate(key):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    fixtures=read(key+'/fixtures.json')
    case=fixtures['csprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/csprobe.msi'
    target='/Applications/Windows/'+case['product']
    path=docs+'report.bin'
    log=(w/key/'boot1.log').read_text()
    need(x['build']==stamp['build'] and 'ENGINE_OS_KERNEL_ENTRY build='+stamp['build'] in log,'build')
    need(x['runtime']==stamp['runtime'] and len(x['runtime'])==3,'runtime')
    need(x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk'],'clone')
    need(not re.search(r'M8_JOB_FAILED|M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',log,re.I),'guest health')
    need(case['arch']==('Intel;1033' if bits==32 else 'x64;1033'),'installer architecture')
    need(path not in x['before']['files'] and target not in x['before']['files'],'clean')
    need(path not in x['install-csprobe']['disk']['files'],'no early report')
    need(sha(challenge)==fixtures['challenge'],'seed')
    raw=(w/key/'report.bin').read_bytes()
    pid,owner,tids=report(bits,raw)
    for disk in [x['before'],x['boot1-begin'],x['install-csprobe']['disk'],x['live']['disk'],x['run']['disk'],x['boot1-end']]:
        hashes=disk['hashes']
        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if target in disk['files']:
            need(hashes[target+'/csprobe.exe']['sha256']==case['files']['csprobe.exe'],'actual PE')
        if path in disk['files']:need(hashes[path]['sha256']==sha(raw) and bytes.fromhex(hashes[path]['hex'])==raw,'report bytes')
    need(target+'/product.bin' in x['boot1-end']['files'] and path in x['boot1-end']['files'],'installed')
    need('finished' in x['run']['worker'] and 'contending' in x['live']['worker'],'worker')
    need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    slots=x['live']['slots']
    need(slots[0]['token']==owner and any(v['state']==3 and v['token'] in tids for v in slots[1:]),'live T142_PARK')
    need(path not in x['live']['disk']['files'],'live timing')
    for stage in ['review-csprobe','install-csprobe','run']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')
    for spot in [4,5,6,7,8,12+7,12+12,12+15,12+17,12+19,12+21,12+23,12+24,12+26,12+27,12+29,12+30,12+33,12+34,12+36,12+39,331]:
        altered=bytearray(raw)
        altered[spot*4]^=1
        try:report(bits,altered)
        except ValueError:pass
        else:raise ValueError('accepted changed word '+str(spot))
    print(key,'8 rounds, 22 altered reports rejected, no 1117 indication')
for k in ['cs32','cs64']:validate(k)
