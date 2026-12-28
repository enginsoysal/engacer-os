from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='5da31f5f98d899bc2da3791c5b04cf90400fa8c2','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==9472,'size')
    h=struct.unpack_from('<64I',raw)
    pid=h[1]
    need(pid and h[:10]==(bits,pid,1,1,1,fresh,0,127,1,2) and h[56]==1,'headers '+str(h[:12]))
    need(raw[64:192]==challenge,'challenge')
    messages={0:'The operation completed successfully.',2:'The system cannot find the file specified.',5:'Access is denied.',6:'The handle is invalid.',87:'The parameter is incorrect.'}
    for wide in (0,1):
        params=[(4096,2,0,128,0),(4608,5,1033,20,0),(4352,2,0,0,0),(4864,5,1024,200+challenge[fresh+wide],0),(4096,5,0,19,122),(4096,0x6da321,0,128,317),(4096,5,1043,128,1815),(1024,5,0,128,50),(4352,0x6da321,0,0,317),(4096,6,0,128,0),(4608,87,1033,128,0),(4352,0,1033,1,0)]
        for idx,(flags,code,lang,cap,err) in enumerate(params):
            slot=12*wide+idx
            row=raw[256+384*slot:640+384*slot]
            r=struct.unpack_from('<16I',row)
            allocated=bool(flags&256 and not err)
            message=messages[code]+'\r\n' if not err else ''
            n=len(message)
            data=(message+'\0').encode('utf-16-le' if wide else 'ascii') if n else b''
            extra=max(cap-n-1,0)*(wide+1) if allocated else 0
            need(r[:6]==(flags,code,lang,cap,wide,n) and (not err or err==r[6]),f'slot {slot} calls {r[:11]} expected {params[idx]} bytes {row[72:124]!r}')
            need(r[7:11]==(1,allocated,extra,allocated),f'slot {slot} allocation and release {r[:11]}')
            need(row[64:]==b'\xcc'*8+data+b'\xcc'*(312-len(data)),f'slot {slot} message and guard bytes {row[64:160]!r}')
    return pid
def report(bits,raw,fresh):
    a=one(bits,raw,0)
    b=one(bits,fresh,1)
    need(a!=b,'PID reuse')
    return a,b
def validate(key):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    fixtures=read(key+'/fixtures.json')
    case=fixtures['msgprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/msgprobe.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-msgprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']
        need(docs+'never-staged-68324.msg' not in disk['files'],'expected missing file')
        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/msgprobe.exe']['sha256']==case['files']['msgprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-msgprobe','install-msgprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[0,12,20,24,32,36,64]+[256+384*i+off for i in range(24) for off in (20,28,32,36,40,64,72,383)]+[256+384*i+24 for i in (4,5,6,7,8,16,17,18,19,20)]
    for spot in spots:
        altered=bytearray(raw)
        altered[spot]^=1
        try:report(bits,altered,fresh)
        except ValueError:pass
        else:raise ValueError('accepted changed byte '+str(spot))
    print(key,'processes',pids,'48 message calls',len(spots),'altered reports rejected, no 1117 indication')
for k in ['msg32','msg64']:validate(k)





