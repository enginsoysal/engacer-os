from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['profile']=='distros/engacer-m14-api10.json','profile')
need(stamp['source']=='1d8d775dc41092d4f40e10656de8c77ba1335e46','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
temp='C:\\Users\\Owner\\AppData\\Temp\\'
leaf=''.join(chr(65+n%26) for n in challenge[:8])
def cpu(key,x):
    bits=int(key[-2:])
    cpus=x['cpus']
    need(sorted((v['cpu-index'],v['apic']) for v in cpus)==[(0,0),(1,1)],'vCPU topology')
    code=(w/Path(key).name/'headers.log').read_text()
    ip=sum(int(re.search(k+r': (0x[0-9A-Fa-f]+)',code)[1],16) for k in ('AddressOfEntryPoint','ImageBase'))
    rows=read(key+'/cpu.json')['records']
    want={ip}
    if bits==32:
        blob=x['controls']
        from exports_check import checked
        want.update(checked(blob))
    need(all(r['cpl']==3 and int(r['ip'],16) in want and 'DPL=3 CS'+str(bits) in r['cs'] for r in rows),'guest entry mode')
    visits={hex(v):sum(int(r['ip'],16)==v for r in rows) for v in want}
    minima={address:1 for address in visits}
    if bits==32:
        # Require all observed reads, attempts at creating, and removal calls.
        for index,(name,args,lib) in enumerate(blob['kernel_slots']):
            if name in ['CreateDirectoryW','RemoveDirectoryW','GetFileAttributesW','DeleteFileW']:
                minima[hex(0x40000000+index*16)]={'CreateDirectoryW':7,'RemoveDirectoryW':7,'GetFileAttributesW':8,'DeleteFileW':1}[name]
    def tracecheck(counts):
        need(all(counts.get(k,0)>=minimum for k,minimum in minima.items()),'missing user-mode entry '+repr(counts))
    tracecheck(visits)
    for k in minima:
        mutant=visits.copy()
        mutant[k]=minima[k]-1
        try:tracecheck(mutant)
        except ValueError:pass
        else:raise ValueError('accepted missing measurement')
    print(key,'CPL3 entry samples',visits)

def validate(key):
    x=read(key+'/observation.json')
    log=(w/key/'boot1.log').read_text()
    case=read(key+'/fixtures.json')['ancqa']
    path='/Users/Owner/Downloads/ancqa.exe'
    need(x['build']==stamp['build'] and 'ENGINE_OS_KERNEL_ENTRY build='+stamp['build'] in log,'build')
    need(x['runtime']==stamp['runtime'] and len(x['runtime'])==3,'runtime')
    need(x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk'],'clone')
    need(not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',log,re.I),'guest health')
    sig=0
    for b in challenge:sig=(131*sig+b)&0xffffff
    code=0x38000000|sig
    def check(log,x):
        need(f'M142_ROOT_EXIT pid=0x0000000000000009 code=0x{code:016x}' in log,'expected guest checksum')
        need(re.findall(r'M8_JOB_FAILED code=(0x[0-9a-f]+)',log)==[f'0x{code:016x}'],'only the deliberate checksum exit')
        if key=='anc32':
            def result(name):
                return [(int(a,16),int(b,16)) for a,b in re.findall(r'WIN32_RETURN pid=0x0000000000000009 api='+name+r' result=(0x[0-9a-f]+) last=(0x[0-9a-f]+)',log)]
            need(result('CreateDirectoryW')[:7]==[(0,183)]*7,'exact existing directories')
            need([a for a,_ in result('GetFileAttributesW')]==[16]*7+[0xffffffff],'queried metadata')
            need(result('RemoveDirectoryW')[:6]==[(0,3),(0,5),(0,5)]*2,'exact removal results')
            need(result('CreateFileW')[:3]==[(0xffffffff,2),(0xffffffff,5),(0xffffffff,5)],'exact foreign and AppData denials')
            for name in ('ReadFile','WriteFile','DeleteFileW'):
                need([a for a,_ in result(name)]==[1],'real private '+name)
        need(len(x['staged-samples'])==1,'one private sample')
        moment=x['staged-samples'][0]
        for disk in (x['before'],moment,x['boot1-end']):
            need(disk['hashes'][path]['sha256']==case['sha256'],'unchanged caller')
            for item,expected in [('/Users/QASecond/other.bin',challenge[::-1]),('/Users/Owner/AppData/secret.bin',challenge)]:
                need(disk['hashes'][item]['sha256']==sha(expected),'unchanged denied fixture')
            need('/Users/Owner/AppData/sandbox.bin' not in disk['files'],'outside write')
            hits=[f for f in disk['files'] if f.endswith('/proof.bin')]
            if disk is moment:
                need(len(hits)==1 and hits[0].startswith('/Applications/Windows/') and hits[0].endswith('/.Engacer/Temp/'+sha(b'/Users/Owner')[:32]+'/'+leaf+'/proof.bin'),'private location')
                v=disk['hashes'][hits[0]]
                need(v['size']==128 and v['sha256']==sha(challenge) and bytes.fromhex(v['hex'])==challenge,'private bytes')
            else:need(not hits,'cleanup')
    check(log,x)
    import copy
    for i in range(5):
        mod=copy.deepcopy(x)
        alt=log
        rec=mod['staged-samples'][0]
        if i==0:alt=log.replace(f'code=0x{code:016x}','code=0')
        elif i==1:rec['hashes']['/Users/Owner/AppData/secret.bin']['sha256']=sha(b'')
        elif i==2:rec['hashes']['/Users/QASecond/other.bin']['sha256']=sha(b'')
        elif i==3:rec['files'].append('/Users/Owner/AppData/sandbox.bin')
        else:rec['hashes'][next(f for f in rec['files'] if f.endswith('/proof.bin'))]['hex']='00'
        try:check(alt,mod)
        except ValueError:pass
        else:raise ValueError('accepted false evidence '+str(i))
    if key=='anc32':
        for name in ('CreateDirectoryW','GetFileAttributesW','RemoveDirectoryW','CreateFileW','ReadFile','WriteFile','DeleteFileW'):
            alt=log.replace('api='+name+' result=', 'omitted=',1)
            try:check(alt,x)
            except ValueError:pass
            else:raise ValueError('accepted missing call '+name)
    cpu(key,x)
    print(key,'setup checksum',hex(code),'5 evidence mutations rejected, no 1117 indication')
for k in ('anc32','anc64'):validate(k)
