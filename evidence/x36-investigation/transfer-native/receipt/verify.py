from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['profile']=='distros/engacer-m14-api10.json','profile')
need(stamp['source']=='518886ebb97374f305536824cb3cc1a3a3b9bb2c','source')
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
        required={'CreateDirectoryW':2,'CreateFileW':2,'WriteFile':2,'CloseHandle':2}
        for index,(name,args,lib) in enumerate(blob['kernel_slots']):
            if name in required:minima[hex(0x40000000+index*16)]=required[name]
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
    case=read(key+'/fixtures.json')['xfrqa']
    path='/Users/Owner/Downloads/xfrqa.msi'
    need(x['build']==stamp['build'] and 'ENGINE_OS_KERNEL_ENTRY build='+stamp['build'] in log,'build')
    need(x['runtime']==stamp['runtime'] and len(x['runtime'])==3,'runtime')
    need(x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk'],'clone')
    need(not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',log,re.I),'guest health')
    source=bytes(b^(i>>6) for i,b in enumerate((challenge*65)[:8307]))
    exp=[0]*128
    exp[:8]=[28,9,1,0,1,0,0,183]
    exp[16:32]=[1,0,1,0,1,0,1,0,0,50,0,80,0,183,0,2]
    exp[32:43]=[0,0,0,0,0,2,0,2,2,2,0]
    ok=key=='ok32'
    product=case['product']
    root='/Applications/Windows/'+product+'/'
    staged='/Data/Windows/InstallerStage/'+product+'-1.tmp'
    genuine=read('pe.json')
    need(genuine['machine']==332 and genuine['entry']>0 and genuine['executable'],'PE structure')
    digest=genuine['sha256'] if ok else sha(b'MZ'+bytes([7])*2046)
    need(case['payload_sha']==digest and case['payload_bytes']==2048 and genuine['size']==2048,'input')
    fields=['M142_ROOT_EXIT pid=0x0000000000000009 code=0x0000000000000000','W8_SETUP_REJECT missing executable output']
    def check(log,x):
        need(log.count(fields[0])==1 and log.count(fields[1])==int(not ok),'setup result')
        after=log.split(fields[0])[1]
        need('M8_JOB_DONE code=0x0000000000000000' in after if ok else fields[1]+'\nM8_JOB_FAILED code=0x0000000000000002' in after,'receipt decision')
        need(re.findall('M8_JOB_FAILED code=(0x[0-9a-f]+)',log)==['0x0000000000000032']+([] if ok else ['0x0000000000000002']),'other failure')
        need(12015 in x['review-xfrqa']['buttons'] and 12017 in x['stage']['buttons'],'offer and staging')
        need(x['stage']['disk']['hashes'].get(staged,{}).get('sha256')==case['helper_sha'],'actual staged helper')
        for s in [x['before'],x['boot1-end']]:
            need(s['hashes'][path]['sha256']==case['sha256'],'unchanged caller')
        def files(s,part):
            hashes=s['hashes']
            return hashes.get(part+'install.log',{}).get('sha256')==sha(b'installer returned success') and hashes.get(part+'result.exe',{}).get('sha256')==digest and hashes[part+'result.exe']['size']==2048
        drive='/Drive/Program Files/QAReceipt/'
        hits=[(s['generation'],p[:-len('result.exe')]) for s in x['staged-samples'] for p in s['hashes'] if p.startswith(root+'.Engacer/Setup/') and p.endswith('.pending'+drive+'result.exe') and files(s,p[:-len('result.exe')])]
        need(hits,'incomplete transient output')
        prefix=hits[-1][1].split('.pending/Drive')[0]
        for s in (x['setup']['disk'],x['boot1-end']):
            need(s['generation']>hits[-1][0] and staged not in s['files'],'staging lifetime')
            bins={p for p in s['hashes'] if p.startswith(root)}
            if ok:
                need(bins=={prefix+'/review.bin',prefix+'/source.exe',root+'product.bin',prefix+drive+'install.log',prefix+drive+'result.exe'},'wrong registration')
                need(files(s,prefix+drive) and s['hashes'][prefix+'/source.exe']['sha256']==case['helper_sha'] and s['hashes'][prefix+'/review.bin']['size']==128 and s['hashes'][root+'product.bin']['size']==1024,'published metadata or contents')
            else:need(not bins,'invalid registration')
    check(log,x)
    import copy
    for i in range(5):
        mod=copy.deepcopy(x);alt=log
        if i==0:alt=log.replace(fields[0],'omitted')
        if i==1:alt=log.replace(fields[1],'omitted') if not ok else log+fields[1]
        if i==2:mod['stage']['disk']['hashes'][staged]['sha256']=sha(b'')
        if i==3:mod['staged-samples']=[]
        if i==4:
            if ok:del mod['boot1-end']['hashes'][root+'product.bin']
            else:mod['boot1-end']['hashes'][root+'product.bin']={'size':1024}
        try:check(alt,mod)
        except ValueError:pass
        else:raise ValueError('accepted false evidence '+str(i))
    cpu(key,x)
    print(key,'exit zero, published',ok,'5 evidence mutations rejected, no 1117 indication')
for k in ('no32','ok32'):validate(k)
