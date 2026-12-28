from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='4d8497e20ceeca62765938a26a124c9d39969792','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==6400,'size')
    h=struct.unpack_from('<7I',raw)
    pid,dll,exe=h[1],h[2],h[4]
    need(raw[96:224]==challenge,'challenge contents')
    need(h==(bits,pid,dll,0x638d2501,exe,fresh,1) and pid and dll and exe!=dll,'dll return / header '+str(h))
    root='C:\\Program Files'+(' (x86)' if bits==32 else '')+'\\ModProbe\\'
    app=root+'modprobe.exe'
    peer=root+'marker.dll'
    for wide in [0,1]:
        for j,(handle,name,cap) in enumerate([(0,app,104),(exe,app,104),(dll,peer,104),(0x9911,None,104),(0,app,0),(0,app,1),(0,app,7),(0,app,len(app)),(0,app,len(app)+1),(dll,peer,6),((dll+1)&0xffffffff,None,104),(dll,None,104)]):
            slot=12*wide+j
            rec=raw[256+256*slot:512+256*slot]
            descriptor=struct.unpack_from('<5I',rec)
            fail=(name is None or not cap)
            result=0 if fail else min(len(name),cap)
            err=126 if name is None else 122 if result==cap else 0x731
            want=(handle,cap,wide,result,err)
            need(descriptor==want,f'{bits} {fresh} slot {slot} {descriptor} != {want} bytes {rec[24:110]!r}')
            data=b'' if fail else (name[:cap-1]+'\x00').encode('utf-16-le' if wide else 'ascii')
            need(rec[20:]==b'\xcc'*4+data+b'\xcc'*(232-len(data)),f'path or canary {bits} slot {slot} {rec[24:120]!r}')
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
    case=fixtures['modprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/modprobe.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-modprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']
        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/modprobe.exe']['sha256']==case['files']['modprobe.exe'],'actual PE')
            need(hashes[target+'/marker.dll']['sha256']==case['files']['marker.dll'],'actual DLL')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-modprobe','install-modprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[0,12,20,24,96]+[256+slot*256+off for slot in range(24) for off in [12,16,20,24,255]]
    for spot in spots:
        altered=bytearray(raw)
        altered[spot]^=1
        try:report(bits,altered,fresh)
        except ValueError:pass
        else:raise ValueError('accepted changed byte '+str(spot))
    print(key,'processes',pids,'48 A/W module calls',len(spots),'altered reports rejected, no 1117 indication')
for k in ['mod32','mod64']:validate(k)

