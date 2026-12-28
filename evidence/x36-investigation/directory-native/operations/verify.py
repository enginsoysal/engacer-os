from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='69326e835f946069b185db9fbcba9bb0fdd98f26','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==1024,'size')
    h=struct.unpack_from('<256I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,255,0,fresh,0,127),'headers '+str(h[:12]))
    need(h[50:53]==(1,1,1) and h[56]==1,'readback and library release '+str(h[:57]))
    need(raw[320:416]==challenge[:32]+challenge[64:],'target bytes')
    if not fresh:
        need(raw[256:320]==challenge[:64],'unchanged source/target')
        good={8:1,10:16,14:1,15:1,16:1,17:1,36:1,37:1,38:1,40:1,42:1,44:1,46:32}
        bad={12:183,18:145,20:183,22:50,24:1113,26:1113,28:1113,30:1113,32:1113,34:1113,48:5}
    else:
        good={8:16,12:1,16:1,18:1,20:1}
        bad={10:145,14:2,22:2}
    for i,v in good.items():need(h[i]==v,f'index {i} expected {v} got {h[:53]}')
    for i,error in bad.items():
        need(h[i:i+2]==((0xffffffff if fresh and i in (14,22) else 0),error),f'negative {i} expected {error} got {h[:53]}')
    return pid
def metadata(disk,docs,index):
    root=docs+'dir-\u0130\u6587\U0001f680'
    targets={root+'/beta':challenge[:32],root+'/wide':challenge[64:96],root+'/fourth':challenge[96:]}
    selected={p for p in disk['files'] if p.startswith((docs+'dir-',docs+'bad-'))}
    need(selected==({root,*targets} if index==3 else set()),f'actual paths {index} {selected}')
    if index==3:
        for name,value in targets.items():
            row=disk['hashes'][name]
            need(row['sha256']==sha(value) and bytes.fromhex(row['hex'])==value,'target file content')
def report(bits,raw,fresh):
    a=one(bits,raw,0)
    b=one(bits,fresh,1)
    need(a!=b,'PID reuse')
    return a,b
def validate(key):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    fixtures=read(key+'/fixtures.json')
    case=fixtures['dirprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/dirprobe.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-dirprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']
        metadata(disk,docs,index)
        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/dirprobe.exe']['sha256']==case['files']['dirprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-dirprobe','install-dirprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in [0,2,3,4,5,6,7,8,10,*range(12,39),40,42,44,46,48,49,50,51,52,56,*range(64,104)]]
    for spot in spots:
        altered=bytearray(raw)
        altered[spot]^=1
        try:report(bits,altered,fresh)
        except ValueError:pass
        else:raise ValueError('accepted changed byte '+str(spot))
    disk=x['run']['disk']
    fake={**disk,'files':disk['files']+[docs+'bad-extra']}
    try:metadata(fake,docs,3)
    except ValueError:pass
    else:raise ValueError('accepted extra file')
    print(key,'extra path rejected')
    print(key,'processes',pids,'Unicode file operations',len(spots),'altered reports rejected, no 1117 indication')
for k in ['dir32','dir64']:validate(k)







