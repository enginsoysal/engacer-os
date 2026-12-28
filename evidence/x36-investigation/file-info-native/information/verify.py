from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='25374711dff7703425fb39f7a3229f921400bbc1','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
import zlib
times=[[133000000000000000+10000000*(3*i+j)+challenge[2+3*i+j] for j in range(3)] for i in [0,1]]
attrs=[0x22,0x24]
sizes=[1+64*i+(challenge[i]&63) for i in [0,1]]
def metadata(hashes,docs,index):
    slots=[]
    for i in [0,1]:
        name=docs+f'record-{i+1}.bin'
        need((name in hashes)==(index>=3),'creation timing')
        records=[]
        for path,row in hashes.items():
            data=bytes.fromhex(row.get('hex',''))
            if len(data)!=552 or data[264:520].split(b'\0')[0]!=name.encode():continue
            need(row['sha256']==sha(data) and struct.unpack_from('<Q',data)[0]==0x314d464e4534314d and data[8:264].split(b'\0')[0]==b'/Users/Owner','record and owner')
            need('/Files/' in path,'protected metadata root '+path)
            records.append(struct.unpack_from('<QQQI',data,520))
        need(records==([] if index<3 else [(*times[i],attrs[i])]),f'actual metadata {index}: {records}')
        if index>=3:
            row=hashes[name]
            b=challenge[:sizes[i]]
            need(row['sha256']==sha(b) and bytes.fromhex(row['hex'])==b,'content')
            path,first,n,crc,kind=struct.unpack('<256sQQII',bytes.fromhex(row['catalog']))
            need(path.split(b'\0')[0]==name.encode() and n==len(b) and zlib.crc32(b)==crc and kind==1,'actual catalog entry')
            slots.append(row['slot'])
    if index>=3:need(len(set(slots))==2 and all(0<slot<=12288 for slot in slots),'distinct files')
    return slots
def one(bits,raw,fresh):
    need(len(raw)==896,'size')
    h=struct.unpack_from('<64I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,7,0,fresh,0,127) and h[56]==1,'headers '+str(h[:12]))
    need(h[8:15]==(1-fresh,)*6+(1,) and h[48:53]==(1,1,1,0,87),'files and NULL '+str((h[8:15],h[48:53])))
    need(raw[64:192]==challenge,'challenge')
    for j in range(8):
        r=raw[256+80*j:336+80*j]
        ok,error=struct.unpack_from('<II',r)
        if j in [3,4,6,7]:
            need((ok,error)==(0,6) and r[8:]==b'\xcc'*72,f'stale handle {j} {ok,error}')
            continue
        i=int(j==2)
        need(ok==1 and r[8:16]==b'\xcc'*8 and r[68:]==b'\xcc'*12,'canary')
        fields=struct.unpack_from('<IQQQIIIIII',r,16)
        need(fields==(attrs[i],*times[i],0,0,sizes[i],1,0,slots[i]),f'case {j} {fields} vs slot {slots[i]}')
    return pid
def cpu(key,x):
    bits=int(key[-2:])
    cpus=x['cpus']
    need(sorted((v['cpu-index'],v['apic']) for v in cpus)==[(0,0),(1,1)],'vCPU topology')
    code=(w/key/'headers.log').read_text()
    ip=sum(int(re.search(k+r': (0x[0-9A-Fa-f]+)',code)[1],16) for k in ('AddressOfEntryPoint','ImageBase'))
    rows=read(key+'/cpu.json')['records']
    need(len(rows)==2 and all(r['cpl']==3 and int(r['ip'],16)==ip and 'DPL=3 CS'+str(bits) in r['cs'] for r in rows),'guest entry mode '+str(rows))
def report(bits,raw,fresh):
    a=one(bits,raw,0)
    b=one(bits,fresh,1)
    need(a!=b,'PID reuse')
    return a,b
def validate(key):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    fixtures=read(key+'/fixtures.json')
    case=fixtures['infprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/infprobe.msi'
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
    global slots
    slots=metadata(x['run']['disk']['hashes'],docs,3)
    pids=report(bits,raw,fresh)
    actual={}
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-infprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']
        need(metadata(hashes,docs,index)==(slots if index>=3 else []),'stable slots')

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/infprobe.exe']['sha256']==case['files']['infprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-infprobe','install-infprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in [0,2,3,4,5,6,7,*range(8,15),16,*range(48,53),56]]+[256+80*i+j for i in range(8) for j in [0,8,*range(16,69,4),79]]+[260+80*i for i in (3,4,6,7)]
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
    print(key,'false topology rejected')
    print(key,'processes',pids,'file information',len(spots),'altered reports rejected, no 1117 indication')
for k in ['inf32','inf64']:validate(k)














