from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='341beb662afa06993cf5e2439d6498b78c909948','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==512,'size')
    h=struct.unpack_from('<128I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,15,1+fresh,fresh,0,127),'headers '+str(h[:12]))
    need(raw[256:384]==challenge and h[44:46]==(1,1),'readback and library release '+str(h[:46]))
    initial=0x26 if fresh else 0x20
    for i,v in {8:initial,10:initial,12:1,14:0x22,16:1,18:0x24,22:0x24,26:0x24,40:1,42:128 if fresh else 0x26}.items():
        need(h[i]==v,f'index {i} expected {v} got {h[:46]}')
    for i,error in {20:50,24:50,28:1113,30:1113,32:2,34:2,36:2,38:2}.items():
        need(h[i:i+2]==((0xffffffff if i in (30,34,38) else 0),error),f'negative {i} expected {error} got {h[:46]}')
    return pid
def metadata(hashes,docs,index):
    name=docs+'attrs-\u0130\u6587\U0001f680.dat'
    need(docs+'absent-85246.dat' not in hashes and not any(k.startswith(docs+'bad-') for k in hashes),'negative files')
    need((name in hashes)==(index>=3),'creation timing')
    records=[]
    for path,row in hashes.items():
        data=bytes.fromhex(row.get('hex',''))
        if len(data)!=552 or data[264:520].split(b'\0')[0]!=name.encode():continue
        need(row['sha256']==sha(data) and struct.unpack_from('<Q',data)[0]==0x314d464e4534314d and data[8:264].split(b'\0')[0]==b'/Users/Owner','record and owner')
        need('/Files/' in path,'protected metadata root '+path)
        records.append(struct.unpack_from('<I',data,544)[0])
    need(records==([] if index<3 else [0x26] if index==3 else [128]),f'stored attributes {index}: {records}')
    if index>=3:need(hashes[name]['sha256']==sha(challenge) and bytes.fromhex(hashes[name]['hex'])==challenge,'file content')
def report(bits,raw,fresh):
    a=one(bits,raw,0)
    b=one(bits,fresh,1)
    need(a!=b,'PID reuse')
    return a,b
def validate(key):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    fixtures=read(key+'/fixtures.json')
    case=fixtures['atrprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/atrprobe.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-atrprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']
        metadata(hashes,docs,index)
        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/atrprobe.exe']['sha256']==case['files']['atrprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-atrprobe','install-atrprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in [0,2,3,4,5,6,7,*range(8,44,2),21,25,29,31,33,35,37,39,44,45,64,95]]
    for spot in spots:
        altered=bytearray(raw)
        altered[spot]^=1
        try:report(bits,altered,fresh)
        except ValueError:pass
        else:raise ValueError('accepted changed byte '+str(spot))
    attrs=x['run']['disk']['hashes']
    for path,row in attrs.items():
        data=bytearray.fromhex(row.get('hex',''))
        if len(data)==552 and data[264:].startswith((docs+'attrs-').encode()):
            data[544]^=1
            fake={**attrs,path:{**row,'hex':data.hex(),'sha256':sha(data)}}
            try:metadata(fake,docs,3)
            except ValueError:break
            else:raise ValueError('accepted false metadata')
    else:raise ValueError('no metadata mutation')
    print(key,'false metadata rejected')
    print(key,'processes',pids,'Unicode attributes',len(spots),'altered reports rejected, no 1117 indication')
for k in ['atr32','atr64']:validate(k)






