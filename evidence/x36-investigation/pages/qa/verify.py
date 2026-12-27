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
f=read("fixtures.json")
case=f['pages']
base=read("base/base.json")
challenge=(w/'inputs/challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
root='/Applications/Windows/'+case['product']+'/'
def healthy(log):
    need("ENGINE_OS_KERNEL_ENTRY build="+pin["build"] in log,"boot")
    need(not re.search(r"KERNEL_PANIC|QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE|\b1117\b|M8_PROCESS_FAULT",log,re.I),"health")
def present(disk,path,digest):
    need(path in disk['files'] and disk['hashes'].get(path,{}).get('sha256')==digest,'missing/changed '+path)
def check_report(blob,segment,d):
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
def verify(d,logs,blob):
    need(d['iso']==base['iso']==pin['iso'] and d['build']==base['build']==pin['build'],'media')
    need(pin['commit']=='e54a5e430a047311fd659231b88c86632b0bee1c','source')
    need(d['proof']['source_sha256']==d['proof']['clone_sha256']==base['disk'],'clone')
    need(sha(challenge)==f['challenge'] and len(challenge)==128,'challenge')
    need(re.fullmatch(r'[0-9a-f]{64}',case['sha256']) and case['arch']=='Intel;1033','MSI')
    for log in logs:healthy(log)
    need('M6_INSTALL_PASS' in logs[0] and 'M7_DESKTOP_READY build='+pin['build'] in logs[1],'installation')
    before=d['before']
    need(set(before['files'])==set(base['files'])|{'/Users/Owner/Downloads/pages.msi',docs+'challenge.bin'},'clean inputs')
    present(before,docs+'challenge.bin',f['challenge'])
    present(before,'/Users/Owner/Downloads/pages.msi',case['sha256'])
    need(docs+'report.bin' not in before['files'],'preexisting report')
    log=logs[1];end=0
    need('M8_JOB_FAILED' not in log and log.count('M8_JOB_DONE')==3,'jobs')
    for label in ('review-pages','install-pages','run'):
        row=d[label]
        need(row['boot']==1 and end<=row['start']<row['end']<=len(log),'interval')
        end=row['end']
        segment=log[row['start']:end]
        need('M8_JOB_DONE code='+num(0) in segment,'done')
        if label!='run':need(docs+'report.bin' not in row['disk']['files'],'prior report')
    info=check_report(blob,segment,d)
    for disk in (d['install-pages']['disk'],d['run']['disk'],d['boot1-end']):
        present(disk,root+'pages.exe',case['files']['pages.exe'])
        present(disk,root+'.EngacerMSI/source.msi',case['sha256'])
        present(disk,docs+'challenge.bin',f['challenge'])
    for disk in (d['run']['disk'],d['boot1-end']):
        present(disk,docs+'report.bin',sha(blob))
        need(disk['hashes'][docs+'report.bin']['hex']==blob.hex(),'raw bytes')
    return dict(media=pin,details=info,io1117=0)
d=read('trial/observation.json')
logs=[text('base/install.log'),text('trial/boot1.log')]
blob=(w/'trial/report.bin').read_bytes()
print(json.dumps(verify(d,logs,blob),indent=2))
changes=0
for i in range(len(blob)//4):
    altered=bytearray(blob)
    altered[i*4]^=1
    try:check_report(altered,logs[1],d)
    except ValueError:changes+=1
    else:raise RuntimeError('accepted changed word '+str(i))
for name,fn in [
    ('missing observer data',lambda a,b:a['memory'].clear()),
    ('read-only target appears writable',lambda a,b:a['memory']['00000001'].__setitem__(0,a['memory']['00000001'][0].replace('ur-','urw'))),
    ('RX target appears writable',lambda a,b:a['memory']['00000002'].__setitem__(0,a['memory']['00000002'][0].replace('ur-','urw'))),
    ('private neighbor loses writes',lambda a,b:a['memory']['00000003'].__setitem__(1,a['memory']['00000003'][1].replace('urw','ur-'))),
    ('final page stays read-only',lambda a,b:a['memory']['00000004'].__setitem__(0,a['memory']['00000004'][0].replace('urw','ur-'))),
    ('wrong ISO',lambda a,b:a.update(iso='0'*64)),
    ('prewritten result',lambda a,b:a['before']['files'].append(docs+'report.bin')),
    ('wrong image',lambda a,b:a['install-pages']['disk']['hashes'][root+'pages.exe'].update(sha256='0'*64)),
    ('missing page markers',lambda a,b:a['run'].update(worker='')),
    ('1117',lambda a,b:b.__setitem__(1,b[1]+'\nERROR_IO_DEVICE 1117\n'))]:
    a=copy.deepcopy(d);b=logs[:];fn(a,b)
    try:verify(a,b,blob)
    except ValueError:changes+=1
    else:raise RuntimeError(name)
print('Rejected',changes,'changes including one alteration per observed DWORD and 1117.')
if __name__=='__main__':
    subprocess.run([sys.executable,'-B',w/'verify_firefox.py'],check=True)




