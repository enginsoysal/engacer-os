from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='c21a2c91efae29f28d2b3f42e7740ade5f315fbb','source')
challenge=(w/'challenge.bin').read_bytes()
names=read('names.json')
need(len(challenge)==128 and len(set(challenge[i:i+32] for i in range(0,128,32)))==4,'challenge')
need(names['paths']==[names['prefix']+'-'+mode+'-\u0130\u00e7-\u6587-\U0001f680.bin' for mode in ['oem-A','oem-W','ansi-A','ansi-W']],'file names')
for x in names['invalid']:
    try:bytes.fromhex(x).decode('utf-8')
    except UnicodeDecodeError:pass
    else:raise ValueError('invalid name is valid UTF-8')
def report(bits,raw,fresh):
    need(len(raw)==640 and len(fresh)==24,'bytes')
    v=struct.unpack('<160I',raw)
    r=struct.unpack('<6I',fresh)
    pid,owner=v[1:3]
    need(pid and owner and v[:16]==(bits,pid,owner,1,65001,65001,31,0,127,65001,65001,0,1,0,1,640),'header')
    need(r[1] and r[1]!=pid and r[2] and r[:]==(bits,r[1],r[2],1,65001,65001),'fresh process')
    for i in range(4):
        mode=int(i>=2)
        row=v[16+i*20:36+i*20]
        need(row[:3]==(mode,mode,1) and row[4:8]==(1,32,1,1) and row[9:12]==(1,32,1),f'cross-open {i} {row[:12]}')
        need(raw[(28+i*20)*4:(36+i*20)*4]==challenge[i*32:(i+1)*32],'cross-read bytes')
        need(v[96+3*i:99+3*i]==(mode,1,1113),f'invalid input {i}')
    for i in [0,1]:
        t=v[108+16*i:124+16*i]
        tid=t[0]
        need(tid and tid!=owner and t==(tid,i,i,1-i,1-i,65001,65001,tid,0,1,0x2100+i,1,1-i,0,0,0),f'worker {i}')
    need(v[108]!=v[124],'same thread')
    return pid,r[1]
def validate(key):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    fixtures=read(key+'/fixtures.json')
    case=fixtures['cpprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/cpprobe.msi'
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
    actual={docs+n:challenge[i*32:(i+1)*32] for i,n in enumerate(names['paths'])}
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-cpprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']
        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/cpprobe.exe']['sha256']==case['files']['cpprobe.exe'],'actual PE')
        names_on_disk={s for s in disk['files'] if names['prefix'] in s}
        need(names_on_disk==(set(actual) if index>=3 else set()),'added paths')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('OEM at exit' in x['run']['worker'] and 'new process' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-cpprobe','install-cpprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')
    spots=[3,4,5,6,7,8,9,10,11,12,13,16,28,48,68,88,97,98,101,104,107,109,111,120,125,127,136,163]
    for spot in spots:
        altered=bytearray(raw+fresh)
        altered[spot*4]^=1
        try:report(bits,altered[:640],altered[640:])
        except ValueError:pass
        else:raise ValueError('accepted changed word '+str(spot))
    print(key,'processes',pids,'four cross-opens, four invalid paths, two workers,',len(spots),'altered reports rejected, no 1117 indication')
for k in ['cp32','cp64']:validate(k)
