from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='904f4d0fae4df81e3e5019ba7da87d53603afa2a','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==768,'size')
    h=struct.unpack_from('<192I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,127,0,fresh,0,127) and h[56]==1,'headers '+str(h[:12]))
    need(h[9:15]==(0,1,1,0,1,0),'actual APIC and affinity')
    need(raw[64:192]==challenge,'challenge')
    sig=h[8]
    family=(sig>>8)&15
    model=(sig>>4)&15
    if family in (6,15):model+=((sig>>16)&15)*16
    if family==15:family+=(sig>>20)&255
    revision=(model<<8)+(sig&15)
    p,q=struct.unpack_from('<QQ',raw,384)
    need(p and q and abs(p-q)>=65536 and not p%65536 and not q%65536,'allocation alignment '+str((p,q)))
    need(h[100:110]==(1,4,1,4,1,2,8192,4096,1,1),f'page behavior {h[100:110]}')
    for native,offset in enumerate([256,320]):
        row=raw[offset:offset+64]
        layout='<HHI'+('I'*3 if bits==32 else 'Q'*3)+'IIIHH'
        need(row[:8]==b'\xcc'*8 and row[8+struct.calcsize(layout):]==b'\xcc'*(56-struct.calcsize(layout)),'guards')
        arch,pad,page,low,high,mask,count,kind,gran,level,rev=struct.unpack_from(layout,row,8)
        amd=bool(native or bits==64)
        need((arch,pad,page,mask,count,kind,gran)==(9 if amd else 0,0,4096,1,1,8664 if amd else 586,65536),f'layout {bits} {native} {struct.unpack_from(layout,row,8)}')
        need((level,rev)==(family,revision),f'processor {bits} {native}: {level,rev} expected {family,revision} leaf {hex(sig)}')
        need(low==0x400000 and high==(0x5fffffff if bits==32 else 0x1ffffffff),'profile range '+str((hex(low),hex(high))))
        image=0x401000 if bits==32 else 0x140001000
        need(low<=image<=high,'traced entry outside envelope')
        need(0<low<=min(p,q) and high>=max(p+8191,q+4095),f'range {hex(low),hex(high)} vs {hex(p),hex(q)}')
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
    case=fixtures['sysprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/sysprobe.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-sysprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/sysprobe.exe']['sha256']==case['files']['sysprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-sysprobe','install-sysprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    spots=[4*i for i in [0,2,3,4,5,6,7,9,10,11,12,13,14,16,56,*range(100,110)]]+[base+i for base in (256,320) for i in (0,7,8,10,12,63)]+[base+i for base in (256,320) for i in range(16,32+3*bits//8,4)]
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
    print(key,'processes',pids,'system info',len(spots),'altered reports rejected, no 1117 indication')
for k in ['sys32','sys64']:validate(k)













