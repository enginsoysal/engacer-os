from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='5e6bb32dd7f86ab63a75f8c45cbb24b55885be54','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==4096,'size')
    h=struct.unpack_from('<1024I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,1,1,fresh,0,127),'headers '+str(h[:12]))
    need(h[8:13]==(0,50,0,50,1) and h[14]==1,'options and callbacks '+str(h[8:20]))
    need(h[16:21]==(0,1223,1,1,0) and h[24:27]==(1,0,1),'choice/cancellation '+str(h[12:27]))
    for pos,name in ((32,'Documents'),(332,'Downloads')):
        for at,expected in [(pos,name),(pos+132,'C:\\Users\\Owner\\'+name)]:
            expect=(expected+'\0').encode('utf-16le')
            need(raw[at*4:at*4+len(expect)]==expect,'folder '+name+' '+str(at))
        need(raw[pos*4+518:pos*4+520]==b'\x78\x56','display bound')
    need(raw[632*4:632*4+520]==b'\x34\x12'+bytes(516)+b'\x78\x56','display changed on cancel')
    for pos,content in ((932,challenge),(972,bytes(v^0x5c for v in challenge))):
        need(h[pos:pos+4]==(1,1,128,1),'open/read '+str(pos))
        need(raw[4*pos+16:4*pos+144]==content,'file content '+str(pos))
    return pid
def cpu(key,x):
    bits=int(key[-2:])
    cpus=x['cpus']
    need(sorted((v['cpu-index'],v['apic']) for v in cpus)==[(0,0),(1,1)],'vCPU topology')
    code=(w/Path(key).name/'headers.log').read_text()
    ip=sum(int(re.search(k+r': (0x[0-9A-Fa-f]+)',code)[1],16) for k in ('AddressOfEntryPoint','ImageBase'))
    rows=read(key+'/cpu.json')['records']
    need(len(rows)>=2 and all(r['cpl']==3 and int(r['ip'],16)==ip and 'DPL=3 CS'+str(bits) in r['cs'] for r in rows),'guest entry mode '+str(rows))
def report(bits,raw,fresh):
    a=one(bits,raw,0)
    b=one(bits,fresh,1)
    need(a!=b,'PID reuse')
    return a,b
def validate(key):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    fixtures=read(Path(key).name+'/fixtures.json')
    case=fixtures['brprobe']
    docs='/Users/Owner/Documents/'
    msi='/Users/Owner/Downloads/brprobe.msi'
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
    for index,disk in enumerate([x['before'],x['boot1-begin'],x['install-brprobe']['disk'],x['run']['disk'],x['fresh']['disk'],x['boot1-end']]):
        hashes=disk['hashes']

        for k,v in x['runtime'].items():need(hashes[k]['sha256']==v,'runtime bytes')
        need(hashes[msi]['sha256']==case['sha256'] and hashes[docs+'challenge.bin']['sha256']==sha(challenge),'inputs')
        if index>=2:
            need(hashes[target+'/brprobe.exe']['sha256']==case['files']['brprobe.exe'],'actual PE')
        need((path in hashes)==(index>=3) and (docs+'restart.bin' in hashes)==(index>=4),'report timing')
        if index>=3:
            for n,b in {**actual,path:raw,**({docs+'restart.bin':fresh} if index>=4 else {})}.items():
                need(hashes[n]['sha256']==sha(b) and bytes.fromhex(hashes[n]['hex'])==b,'V6 bytes')
    need(target+'/product.bin' in x['boot1-end']['files'],'installed')
    need('first report' in x['run']['worker'] and 'second report' in x['fresh']['worker'],'worker')
    for pid in pids:need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000000' in log,'process exit')
    for stage in ['review-brprobe','install-brprobe','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')

    for stage in ('run','fresh'):
        sample=log[x[stage]['start']:x[stage]['end']]
        need(sample.count('M128_PICKER_CANCELLED')==1,'one cancellation')
        need(sample.count('M146_COMMON_PICKER_OPEN')==3,'three opens')
        need(sample.count('M146_COMMON_PICKER_SELECTED')==2,'two choices')
        for d in (1,2,0):
            for state in (['open','choice'] if d else ['open']):
                screen=(w/key/(stage+'-'+state+'-'+str(d)+'.png')).read_bytes()
                need(screen.startswith(bytes.fromhex('89504e470d0a1a0a')) and len(screen)>1024,'screen')
        need(x[stage]['disk']['hashes']['/Users/Owner/Downloads/challenge.bin']['sha256']==sha(bytes(v^0x5c for v in challenge)),'second file')
    total=0
    common=[0,*range(2,13),14,*range(16,21),24,25,26,32,164,332,464,632,*(pos+i for pos in (932,972) for i in range(36))]
    for other,src in ((False,raw),(True,fresh)):
        for i in common:
            altered=bytearray(src)
            altered[4*i]^=1
            try:report(bits,raw,altered) if other else report(bits,altered,fresh)
            except ValueError:total+=1
            else:raise ValueError('accepted changed field '+str(i))
    cpu(key,x)
    import copy
    fake=copy.deepcopy(x)
    fake['cpus'][0]['apic']=1
    try:cpu(key,fake)
    except ValueError:pass
    else:raise ValueError('accepted false APIC')
    print(key,'false topology rejected')
    print(key,'processes',pids,'QMP folder chooser checks',total,'altered reports rejected, no 1117 indication')
for k in ['brw32','brw64']:
    validate(k)





