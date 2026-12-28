from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='15c17b0453a635f56da89ac72c51955d7d08028f','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==2048,'size')
    h=struct.unpack_from('<512I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,1,0,fresh,0,127) and h[56]==1,'headers '+str(h[:12]))
    need(raw[64:192]==challenge,'challenge')
    def startup(i,abi,process,handles,flags):
        need(h[i:i+2]==(abi,process) and process,'process counters')
        std=struct.unpack_from('<3Q',raw,4*i+8)
        need(all(n<1<<abi for n in std) and tuple(n&0xffffffff for n in std)==handles,'GetStdHandle '+str(std)+' '+str(handles))
        size=68 if abi==32 else 104
        want=bytearray([205]*120)
        want[8:8+size]=bytes(size)
        struct.pack_into('<I',want,8,size)
        struct.pack_into('<I',want,8+(44 if abi==32 else 60),flags)
        struct.pack_into('<3I' if abi==32 else '<3Q',want,8+(56 if abi==32 else 80),*std)
        need(raw[4*i+32:4*i+272]==bytes(want)*2,'startup bytes with guards '+str(i))
    startup(64,bits,pid,(1,2,3),0)
    for k,i in enumerate((144,320)):
        abi=bits if not k else 96-bits
        r=h[i:i+176]
        need(len(set(r[:6]))==6 and r[6:8]==(1,0) and r[8]!=pid,'create '+str(r[:23]))
        msg=b'TAG:'+ (b'\r\nruntime error R6025\r\n- pure virtual function call\r\n' if not fresh else b'')
        need(r[9:23]==(1,1,128,1,0,1,255,1,1,400,1,1,len(msg),1),'pipe IO '+str(r[:23]))
        startup(i+32,abi,r[8],(r[0],r[3],r[5]),256)
        payload=bytearray(b^fresh^(60*k) for b in challenge)
        payload[0]=1+fresh
        struct.pack_into('<11I',payload,4,1,1,0,0,1,1,2,0xffffffff,2,2,0)
        need(raw[4*(i+100):4*(i+132)]==bytes(payload),'app type and mode bytes '+str(r[100:112]))
        need(raw[4*(i+132):4*(i+164)]==msg.ljust(128,b'\0'),'stderr bytes')
    return pid
def cpu(key,x):
    bits=int(key[-2:])
    cpus=x['cpus']
    need(sorted((v['cpu-index'],v['apic']) for v in cpus)==[(0,0),(1,1)],'vCPU topology')
    code=(w/Path(key).name/'headers.log').read_text()
    ip=sum(int(re.search(k+r': (0x[0-9A-Fa-f]+)',code)[1],16) for k in ('AddressOfEntryPoint','ImageBase'))
    rows=read(key+'/cpu.json')['records']
    for abi,addr in [(32,0x401000),(64,0x140001000)]:
        subset=[r for r in rows if int(r['ip'],16)==addr]
        need(len(subset)>=(4 if bits==abi else 2) and all(r['cpl']==3 and 'DPL=3 CS'+str(abi) in r['cs'] for r in subset),'guest entry mode '+str(rows))
    need(ip==(0x401000 if bits==32 else 0x140001000),'entry')
def report(bits,raw,fresh):
    a=one(bits,raw,0)
    b=one(bits,fresh,1)
    need(a!=b,'PID reuse')
    return a,b
def validate(key):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    fixtures=read(Path(key).name+'/fixtures.json')
    case=fixtures['atpprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/atpprobe.msi'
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
    need(not x['run']['dialogs'] and len(x['fresh']['dialogs'])==2,'window count')
    for j,d in enumerate(x['fresh']['dialogs']):
        win=d['window']
        need(win['visible'] and win['title']=='Runtime Error' and not win['parent'],'visible dialog')
        text=' '.join(k['title'] for k in d['children'] if k['parent']==win['handle'])
        if not j:need('runtime error R6025' in text and 'pure virtual function call' in text,'dialog error '+text)
        left,top,width,height=win['bounds']
        expected='close32' if j else 'ok64'
        need(d['action']==expected and (w/key/(expected+'.png')).stat().st_size>1000,'screenshot')
        need(sha((w/key/(expected+'.png')).read_bytes())==['ead884186c75529ce86db9410705b469bab218462ded034e9fd30614d83928d1','bc47c8248db37094f3670e5e6ed518355d8558c9c6da7745aba660c5ee0c9d48'][j],'reviewed screenshot')
        if j:need(d['point']==[left+width-20,top+20],'close')
        else:
            a,b,sw,sh=next(k['bounds'] for k in d['children'] if k['title']=='OK')
            need(d['point']==[left+1+a+sw//2,top+40+b+sh//2],'OK')
    actual={}
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-atpprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            for leaf in ['same.exe','other.exe']:need(hashes[target+'/'+leaf]['sha256']==case['files'][leaf],'child PE')
            need(hashes[target+'/atpprobe.exe']['sha256']==case['files']['atpprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-atpprobe','install-atpprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in [0,*range(2,8),16,56,*range(64,132),*[base+i for base in (144,320) for i in [0,3,5,*range(6,23),*range(32,164)]]]]
    for spot in spots:
        altered=bytearray(raw)
        altered[spot]^=1
        try:report(bits,altered,fresh)
        except ValueError:pass
        else:raise ValueError('accepted changed byte '+str(spot))
    cpu(key,x)
    import copy
    fake=copy.deepcopy(x)
    fake['cpus'][0]['apic']=1
    try:cpu(key,fake)
    except ValueError:pass
    else:raise ValueError('accepted false APIC')
    print(key,'VISUAL FAILURE: x64 CRLF rendered as question marks in ok64.png. x86 close32.png correct. Replay binds the reviewed images and does not infer typography.')
    print(key,'false topology rejected')
    print(key,'processes',pids,'application type error modes',len(spots),'altered reports rejected, no 1117 indication')
for arch,ref in zip(['0x14c','0x8664'],read('host-exports.json'),strict=True):
    need(ref['machine']==arch and {k for k,v in ref['symbols'].items() if v}=={'__set_app_type','_amsg_exit','_set_error_mode'},'reference')
for k in ['atp64']:
    validate(k)

