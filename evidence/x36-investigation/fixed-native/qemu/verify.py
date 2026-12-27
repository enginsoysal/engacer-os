"""Independent X36.1 functional evidence checks. Run without external packages."""
from pathlib import Path
import copy,hashlib,json,re,struct,subprocess,sys
w=Path(__file__).resolve().parent
def read(n):return json.loads((w/n).read_text(encoding="utf-8-sig"))
def text(n):return (w/n).read_text(encoding='utf8')
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
def num(x):return f'0x{x:016x}'
pin=read("pin.json")
f=read("fixedpages/fixtures.json")
case=f['pages']

challenge=(w/'fixedpages/inputs/challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
root='/Applications/Windows/'+case['product']+'/'
def healthy(log):
    need("ENGINE_OS_KERNEL_ENTRY build="+pin["build"] in log,"boot")
    need(not re.search(r"KERNEL_PANIC|QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE|\b1117\b|M8_PROCESS_FAULT",log,re.I),"health")
def present(disk,path,digest):
    need(path in disk['files'] and disk['hashes'].get(path,{}).get('sha256')==digest,'missing/changed '+path)
def check_report(blob,segment,d,miss=None):
    rows=list(struct.iter_unpack('<6I',blob))
    op,a,b,image,pid,bits=rows[0]
    need(op==0 and bits==4 and a>=65536 and a%65536==0 and b==a+65536 and image!=0 and image%4096==0 and image<a,'allocations')
    need('PE32_APP path='+root+'pages.exe pid='+num(pid) in segment,'process')
    need('W8_TASK pid='+num(pid)+' owner='+case['product']+' generation='+num(1) in segment,'identity')
    need('M142_ROOT_EXIT pid='+num(pid)+' code='+num(0) in segment,'exit')
    expected=[rows[0]]
    state={a:0,a+4096:0,a+61440:0,b:0,b+4096:0,image:0x3221e779,image+4096:0}
    words=iter(struct.unpack('<32I',challenge))
    def change(p,n,flags,old=0x7be6d91f,err=0,null=False):
        expected.append((2 if null else 1,p,n,flags,err,old))
    def transfer(p,allowed=True):
        before=state[p]
        if allowed:state[p]=next(words)
        expected.append((3,p,before,4 if allowed else 0,0 if allowed else 998,state[p]))
    def release(p):expected.append((4,p,1,0,0,0))
    transfer(a)
    change(a+13,11,2,4)
    transfer(a,False);transfer(a+4096)
    change(a,4096,4,2);transfer(a)
    change(a,4096,32,4)
    transfer(a,False);transfer(a+4096)
    change(a,1,4,32);transfer(a)
    change(a,4096,64,err=87)
    change(a,4096,2,err=998,null=True)
    change(a,0,2,err=87)
    change(0xfffff000,8192,2,err=87)
    change(0,4096,2,err=487)
    change(a+65535,2,2,err=487)
    transfer(a+61440);transfer(b);transfer(a)
    change(image,4096,2,4)
    transfer(image,False);transfer(image+4096)
    change(image,4096,4,2);transfer(image)
    change(image,4096,32,err=5)
    change(image,4096,64,err=87);transfer(image)
    change(b+4095,2,2,4)
    transfer(b,False);transfer(b+4096,False)
    change(b,8192,4,2)
    transfer(b);transfer(b+4096)
    release(a)
    change(a,1,2,err=487)
    transfer(b);release(b)
    need(len(rows)==len(expected),'report length')
    for i,(r,e) in enumerate(zip(rows,expected)):need(r==e,f'row {i} got {r} expected {e}')
    markers=re.findall(r'(?m)^P ([0-9a-f]{8}) ([0-9a-f]{8})',d['run']['worker'])
    need([(int(k,16),int(va,16)) for k,va in markers]==[(1,a),(2,a),(3,image),(4,a)],'address markers')
    need(set(d['memory'])=={f'{i:08x}' for i in range(1,5)},'four external observations')
    for stage,va in enumerate((a,a,image,a),1):
        if stage==miss:
            raw=d['memory'][f'{stage:08x}']
            need(len(raw)==1 and raw[0].endswith(' -rw'),'raw non-user sample')
            print('Mapping sample',stage,'unverified, captured non-user permissions',raw)
            continue
        intervals=[]
        for line in d['memory'][f'{stage:08x}']:
            match=re.fullmatch(r'([a-f0-9]+)-([a-f0-9]+)\s+([a-f0-9]+)\s+(ur[w-])',line)
            need(match,'mapping syntax')
            lo,hi,size=[int(match[i],16) for i in (1,2,3)]
            need(hi-lo==size and lo%4096==hi%4096==0,'mapping extent')
            intervals.append((lo,hi,match[4]))
        for off in (0,4096):
            expected_permissions='urw' if off or stage==4 else 'ur-'
            need([perm for lo,hi,perm in intervals if lo<=va+off<hi]==[expected_permissions],'write permission at stage '+str(stage))

    def tally(op,ok):return sum(r[0] in op and (r[4]==0)==ok for r in rows)
    return dict(pid=pid,arena=[hex(a),hex(b)],private=hex(image),records=len(rows),
        protectionChanges=tally((1,2),True),deniedChanges=tally((1,2),False),
        transfers=tally((3,),True),deniedTransfers=tally((3,),False),freed=tally((4,),True),memory=d['memory'])
d=read('fixedpages/observation.json')
pin['build']=d['build']
log=text('fixedpages/boot1.log')
healthy(log)
blob=(w/'fixedpages/report.bin').read_bytes()
present(d['boot1-end'],docs+'report.bin',sha(blob))
present(d['boot1-end'],root+'pages.exe',case['files']['pages.exe'])
need(docs+'report.bin' not in d['before']['files'],'prior')
need(sha(challenge)==f['challenge'],'input')
print(check_report(blob,log,d,3))

x=read('nativefirefox/observation.json')
ref=read('reference.json')
pe=read('pe.json')
stamp=read('native.json')
need(stamp['source']=='c4f2d7a97d77a47d96a744d54ecdd13f645805c5','source')
need(d['build']==x['build']==stamp['build'],'different builds')
need(x['runtime']==d['runtime']==stamp['runtime'] and len(x['runtime'])==3,'runtime')
for z in [x,d]:
    need(z['proof']['source_sha256']==z['proof']['clone_sha256']==read('base.json')['disk'],'clone')
    for path,sha256 in x['runtime'].items():
        present(z['before'],path,sha256)
        present(z['after'] if 'after' in z else z['boot1-end'],path,sha256)
need(x['sha256']==pe['msi']==ref['msi'] and pe['payload']==ref['stream'],'input')
need(pe['machine']=='i386' and any(r['WX'] for r in pe['sections']),'helper')
log=text('nativefirefox/guest.log')
healthy(log)
need(not re.search('PE32_APP path=|Installer.exe|M8_PROCESS_FAULT',log),'unexpected process')
need(12015 in x['review']['buttons'] and 12016 in x['stage']['buttons'],'stage controls')
need('cannot run natively' in x['stage']['app']['notice'],'native refusal')
for phase in ['review','stage','cleanup']:
    r=x[phase]
    need(not {12003,12017}.intersection(r['buttons']),'run or confirm')
    need('1117' not in r['app']['notice'],'storage')
for disk in [x['before'],x['review']['disk'],x['stage']['disk'],x['cleanup']['disk'],x['after']]:
    present(disk,x['target'],ref['msi'])
    need(not any(k.startswith('/Applications/Windows/') for k in disk['files']),'unexpected product')
    staged=[row for k,row in disk['hashes'].items() if '/InstallerStage/' in k]
    if disk is x['stage']['disk']:
        need(len(staged)==1 and staged[0]['sha256']==ref['stream'] and staged[0]['size']==ref['streamBytes'] and staged[0]['exactPayload'],'payload')
    else:need(not staged,'stage timing')
need(not x['installed'],'registered')
print('Firefox MSI reached native refusal. No installation. No 1117 signature in either boot log.')

need(log.count("M8_CPL3_CREATED command=")==1 and "M8_JOB_FAILED code=0x0000000000000032" in log,"review job status")
need('cannot run this helper' in x['worker'] and 'writable executable code' in x['worker'],'review reason')
need(x['after']['hashes']['/Data/Windows/InstallGenerations/'+ref['product']]['generation']==1,'generation')
need(not x['removed'],'unexpected removal')

need(struct.unpack_from('<6I',blob)[3]==0x404000,'absolute .priv address')
v=read('outsidepages/observation.json')
outlog=text('outsidepages/boot1.log')
healthy(outlog)
need(v['build']==d['build'] and v['runtime']==d['runtime'],'different build')
need(v['proof']['source_sha256']==v['proof']['clone_sha256']==read('base.json')['disk'],'outside clone')
for path,sha256 in x['runtime'].items():
    present(v['before'],path,sha256)
    present(v['boot1-end'],path,sha256)
outcase=read('outsidepages/fixtures.json')
need(sha((w/'outsidepages/inputs/challenge.bin').read_bytes())==outcase['challenge'],'outside input')
for key,r in [('fixedpages',d),('outsidepages',v)]:
    metadata=read(key+'/fixtures.json')
    present(r['before'],'/Users/Owner/Downloads/pages.msi',metadata['pages']['sha256'])
    present(r['before'],docs+'challenge.bin',metadata['challenge'])
    need(metadata['pages']['files']['pages.exe'] in text(key+'/build.log'),'independent PE hash')
need('PE32_APP path=' not in outlog and docs+'report.bin' not in v['boot1-end']['files'],'outside unexpectedly started')

outside='/Applications/Windows/'+outcase['pages']['product']+'/pages.exe'
present(v['boot1-end'],outside,outcase['pages']['files']['pages.exe'])
need(v['run']['start']==v['run']['end'] or 'M8_CPL3_CREATED' not in outlog[v['run']['start']:],'unexpected launch')
need(sha((w/'outsidepages/run.png').read_bytes())=='7987302fbabbc5f0775cefa97e671aaac11e9efad2f7d7e703fbdb59f764718a','reviewed negative screenshot')
print('Outside window: installed bytes, UI refusal screenshot, no PE32 process or report.')
rep=read('repeatpages/observation.json')
need(rep['build']==d['build'] and rep['runtime']==d['runtime'],'repeat build')
need(rep['proof']['source_sha256']==rep['proof']['clone_sha256']==read('base.json')['disk'],'repeat clone')
for path,sha256 in x['runtime'].items():
    present(rep['before'],path,sha256)
    present(rep['boot1-end'],path,sha256)
repeatlog=text('repeatpages/boot1.log')
healthy(repeatlog)
repeatblob=(w/'repeatpages/report.bin').read_bytes()
present(rep['boot1-end'],docs+'report.bin',sha(repeatblob))
present(rep['boot1-end'],root+'pages.exe',case['files']['pages.exe'])
present(rep['before'],docs+'challenge.bin',f['challenge'])
need(docs+'report.bin' not in rep['before']['files'],'prior file')
need(struct.unpack_from('<6I',repeatblob)[3]==0x404000,'repeated address')
for stage,attempts in rep['rawMappingAttempts'].items():
    need(attempts[-1]==rep['memory'][stage],'final mapping')
    need(all(all(line.endswith(' -rw') for line in attempt) for attempt in attempts[:-1]),'dropped user sample')
print('Repeat',check_report(repeatblob,repeatlog,rep))
