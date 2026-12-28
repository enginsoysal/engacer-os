from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='4f50b9d077718bc5a52b89e78970747e3f56e24f','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==29056,'size')
    h=struct.unpack_from('<64I',raw)
    pid=h[1]
    def ptr(i):return h[i]+(h[i+1]<<32)
    a,b,c=ptr(10),ptr(12),ptr(22)
    size=8193+challenge[fresh]
    side=257+challenge[2+fresh]
    need(pid and h[:10]==(bits,pid,1,1,1,fresh,0,127,size,side),'headers '+str(h[:35]))
    need(a and b and (a+size<=b or b+side<=a) and a==c and max(a,b)<2**bits,'non-overlapping slots and reuse '+str(h[:35]))
    need(ptr(14)==a+1 and h[16]==6,'interior pointer')
    need(ptr(17)==0 and ptr(19)==a and h[21]==6,'second free')
    need(ptr(24)==ptr(26)==ptr(28)==ptr(31)==0 and h[30]==50 and h[33:35]==(1,1),'null free, unsupported movable, clean exit '+str(h[:35]))
    left,right,again=ptr(35),ptr(37),ptr(41)
    need(left and right and left==again and abs(right-left)>=89 and not ptr(39) and not ptr(43) and not ptr(45),'recycled small slot '+str(h[35:47]))
    if bits==32:need(left//4096==right//4096,'shared page')
    data=bytearray(28800)
    for i in range(89):data[19200+9300+i]=challenge[i]^fresh
    for i in range(size):
        data[i]=1+((challenge[i%128]+i+fresh)%255)
        data[19200+i]=(challenge[(i*7)%128]^i^fresh)&255
    for i in range(side):data[19200+8500+i]=(challenge[127-(i%128)]^i^fresh)&255
    need(raw[256:]==data,'bytes, zero-fill or neighbor')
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
    case=fixtures['ramprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/ramprobe.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-ramprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']
        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/ramprobe.exe']['sha256']==case['files']['ramprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-ramprobe','install-ramprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in range(35) if i not in (1,12,13)]+[256+q+t for q in (0,9600,19200) for t in (0,1,4095,4096,8191,8192)]+[256+19200+i for i in (8500,9200,9288,9300,9388)]
    for spot in spots:
        altered=bytearray(raw)
        altered[spot]^=1
        try:report(bits,altered,fresh)
        except ValueError:pass
        else:raise ValueError('accepted changed byte '+str(spot))
    print(key,'processes',pids,'fixed allocation and release',len(spots),'altered reports rejected, no 1117 indication')
for k in ['mem32','mem64']:validate(k)



