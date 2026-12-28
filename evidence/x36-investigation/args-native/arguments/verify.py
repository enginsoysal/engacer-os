from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='987b9fb125dc84af34cec4b89526b00f281054b2','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==640,'size')
    h=struct.unpack_from('<160I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,1,0,fresh,0,127) and h[56]==1,'headers '+str(h[:12]))
    need(raw[64:192]==challenge,'challenge')
    need(h[8:11]==(0,2,0),'missing child '+str(h[8:11]))
    for k,i in enumerate((64,80)):
        width=bits if not k else 96-bits
        need(h[i:i+3]==(1,0,1) and h[i+3] and h[i+3]!=pid and h[i+4] and h[i+5:i+10]==(0,1,100+width+fresh*2+k,1,1),'process '+str(h[i:i+10]))
    need(h[100] and h[101] and h[102:105]==(0,258,1),'joint wait '+str(h[100:105]))
    if bits==32:need(h[100]>>28==8 and h[101]>>29==1 and h[100]&0xfffffff==h[101]&0x1fffffff,'same payload')
    need(h[105:108]==(1,1,1),"parent isolation")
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
def validate_data(entry,expected):
    need(entry['sha256']==sha(expected) and bytes.fromhex(entry['hex'])==expected,'V6 bytes')
def validate(key):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    fixtures=read(Path(key).name+'/fixtures.json')
    case=fixtures['argprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/argprobe.msi'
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
    children={}
    root='C:\\Program Files'+(' (x86)' if bits==32 else '')+'\\ArgProbe\\'
    ids=set(pids)
    for i in range(4):
        k=i%2
        h=struct.unpack('<160I',fresh if i>=2 else raw)
        pid=h[67+16*k]
        need(pid not in ids,'duplicate PID')
        ids.add(pid)
        image=root+('other.exe' if k else 'same.exe')
        directory='C:\\Users\\Owner\\Documents'
        arg=''.join(chr(65+(b&15)) for b in challenge[k*16:k*16+16])
        command=f'"{image}" "two words" "" C:\\folder\\item a\\"b "tail\\\\" {arg} {i}'
        args=[image,'two words','','C:\\folder\\item','a"b','tail\\',arg,str(i)]
        env=['JOBARG='+arg,'QA=two words'] if bits==64 else ['','']
        children[docs+f'child{i}.bin']=struct.pack('<4I128s128s256s'+'128s'*8+'64s64s12I',96-bits if k else bits,pid,len(directory),len(image),directory.encode(),image.encode(),command.encode(),*[x.encode() for x in args+env],1,1,50,1,8,1,8,1,1,1,1,1)
    actual={}
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-argprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        for i,(name,record) in enumerate(children.items()):
            need((name in hashes)==(index>=3+i//2),'child delivery '+name)
            if name in hashes:actual[name]=record
        if index>=2:
            for leaf in ['same.exe','other.exe']:need(hashes[target+'/'+leaf]['sha256']==case['files'][leaf],'child PE')
            need(hashes[target+'/argprobe.exe']['sha256']==case['files']['argprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                validate_data(hashes[n],b)
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-argprobe','install-argprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in [0,*range(2,11),16,56,*range(64,67),*range(69,74),*range(80,83),*range(85,90),102,103,104,105,106,107]]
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
    for name in children:
        original=bytes.fromhex(x['boot1-end']['hashes'][name]['hex'])
        for ix in [272,*range(528,1552,128),1552,1616,*range(1680,1728,4)]:
            altered=bytearray(original)
            altered[ix]^=1
            try:validate_data(dict(sha256=sha(altered),hex=altered.hex()),children[name])
            except ValueError:pass
            else:raise ValueError('accepted altered command or pointer witness')
    print(key,'false topology and 92 altered command data cases rejected')
    print(key,'processes',pids,'same-width and cross-width child',len(spots),'altered reports rejected, no 1117 indication')
for k in ['arg32','arg64']:
    validate(k)

