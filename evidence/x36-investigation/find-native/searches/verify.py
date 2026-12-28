from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='73bf17e4c8180fb3aa4ba03bf9e7872024fbe96f','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
names=['scan-\u0130\u6587\U0001f680.dat','scan-1.dat','scan-2.dat','scan-3.bin','extra.dat']
files={n:challenge[:1+i*22+(challenge[i]&15)] for i,n in enumerate(names)}
def one(bits,raw,fresh):
    need(len(raw)==17152,'size')
    h=struct.unpack_from('<128I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,31,0 if fresh else 5,fresh,0,127) and h[56]==1,'headers '+str(h[:12]))
    seen={}
    handles={}
    errors={4:18,7:18,10:6,11:6,12:18,15:18,17:2,18:2,22:18,24:6,25:6}
    for i in range(26):
        r=raw[512+i*640:1152+i*640]
        op,wide,err,val=struct.unpack_from('<IIIQ',r)
        first=i in (0,1,9,14,17,18,19)
        close=i in (5,8,10,13,16,23,24)
        need(op==(0 if first else 2 if close else 1) and wide==int(i in (1,3,4,5,9,11,12,13,18) or i>=19),'row identity')
        need(r[20:32]==b'\xcc'*12 and r[(624 if wide else 352):]==b'\xcc'*(16 if wide else 288),'canary')
        if i in errors:
            need(err==errors[i] and val==((1<<bits)-1 if first else 0),f'negative {i} got {err} {hex(val)}')
            continue
        if first:
            need(val!=0 and val!=(1<<bits)-1,f'failed search {i} error {err}')
            handles[i]=val
        else:need(val==1,f'row {i} expected success got {val} {err}')
        if close:continue
        attr=struct.unpack_from('<I',r,32)[0]
        hi,lo=struct.unpack_from('<II',r,60)
        width=1+wide
        body=r[76:76+260*width]
        end=next((k for k in range(0,len(body),width) if body[k:k+width]==bytes(width)),None)
        need(end is not None,'missing NUL')
        name=body[:end].decode('utf-16-le' if wide else 'utf8')
        need(name in files and attr==32 and not hi and lo==len(files[name]),f'data {i} {name} {attr} {hi} {lo}')
        seen[i]=name
    need(handles[0]!=handles[1] and handles[9] not in [handles[0],handles[1]],'independent handle identity')
    for slots,want in [([0,2,6],names[:3]),([1,3],names[1:3]),([9,14],names[:1]*2),([19,20,21],names[:3])]:
        need(sorted(seen[j] for j in slots)==sorted(want),f'set {slots} {seen}')
    return pid
def metadata(disk,docs,index):
    targets={docs+n:value for n,value in files.items()}
    selected={p for p in disk['files'] if p.startswith((docs+'scan-',docs+'extra.',docs+'none-'))}
    need(selected==(set(targets) if index>=3 else set()),f'actual paths {index} {selected}')
    if index>=3:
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
    case=fixtures['findprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/findprobe.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-findprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']
        metadata(disk,docs,index)
        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/findprobe.exe']['sha256']==case['files']['findprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-findprobe','install-findprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in [0,2,3,4,5,6,7,56]]+[512+640*i+j for i in range(26) for j in (0,4,20,639)]+[512+640*i+j for i in (0,1,2,3,6,9,14,19,20,21) for j in (32,60,64,76)]+[512+640*i+j for i in (4,7,10,11,12,15,17,18,22,24,25) for j in (8,12)]
    for spot in spots:
        altered=bytearray(raw)
        altered[spot]^=1
        try:report(bits,altered,fresh)
        except ValueError:pass
        else:raise ValueError('accepted changed byte '+str(spot))
    disk=x['run']['disk']
    fake={**disk,'files':disk['files']+[docs+'scan-extra.dat']}
    try:metadata(fake,docs,3)
    except ValueError:pass
    else:raise ValueError('accepted extra file')
    print(key,'extra path rejected')
    print(key,'processes',pids,'file enumeration',len(spots),'altered reports rejected, no 1117 indication')
for k in ['find32','find64']:validate(k)










