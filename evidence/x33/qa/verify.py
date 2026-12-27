"""Verify independent X33 observations, including disk bytes, process identities and failure controls."""
from pathlib import Path
import copy, hashlib, json, re, struct

w=Path(__file__).resolve().parent
def read(n):return json.loads((w/n).read_bytes())
def text(n):return (w/n).read_text(encoding="utf8")
def sha(data):return hashlib.sha256(data).hexdigest()
def need(cond,msg):
    if not cond: raise ValueError(msg)
def num(x):return f'0x{x:016x}'
pin=read("pin.json")
fixture=read("fixtures.json")
base=read("base/base.json")
docs='/Users/Owner/Documents/'
def healthy(log):
    need("ENGINE_OS_KERNEL_ENTRY build="+pin["build"] in log,"boot")
    need(not re.search(r"KERNEL_PANIC|QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE|\b1117\b|M8_PROCESS_FAULT",log,re.I),"health")
def absent(disk,path):
    need(not any(x==path or x.startswith(path+'/') for x in disk['files']+list(disk['hashes'])),'unexpected '+path)
def present(disk,path,digest):
    need(path in disk['files'] and disk['hashes'].get(path,{}).get('sha256')==digest,'missing/changed '+path)
def root(name):return '/Applications/Windows/'+fixture[name]['product']+'/'
def plain(b):return b.split(b'\0',1)[0].decode('ascii')
def raw(disk,path):
    b=bytes.fromhex(disk['hashes'][path]['hex'])
    present(disk,path,sha(b))
    need(len(b)==disk['hashes'][path]['size'],'length')
    return b
def installed(disk,key,damaged=False,staging=False):
    app=fixture[key]
    prefix=root(key)
    b=raw(disk,prefix+'product.bin')
    need(struct.unpack_from('<QII',b)==(0x314e58544d474e45,1,len(b)),'product header')
    need(sha(b[:72]+bytes(32)+b[104:])==b[72:104].hex(),'header checksum')
    need(b[40:72].hex()==app['sha256'] and plain(b[104:144])==app['product'] and plain(b[144:400])=='/Users/Owner','identity')
    need(plain(b[752:784])==app['version'],'version')
    gen=struct.unpack_from('<Q',b,920)[0]
    need(gen>0,'generation')
    present(disk,prefix+'.EngacerMSI/source.msi',app['sha256'])
    for f,digest in app['files'].items():
        if damaged and f=='sample.dll':absent(disk,prefix+f)
        else:present(disk,prefix+f,digest)
    if not staging:absent(disk,prefix+'.EngacerMSI/maintenance')
    return gen,sha(b)
jobs=[['review-a1','install-a1','review-b','install-b','start1','original','review-a2','update','updated','stop1'],
      ['start2','damaged','repair','repaired','review-a3','reject','preserved','stop2'],
      ['start3','cold','stop3'],[]]
steps=['original','updated','damaged','repaired','preserved','cold']
def result(d,label,i,segment,service,binaries):
    disk=d[label]['disk']
    file='result%d'%i
    b=binaries[file]
    need(raw(disk,docs+file+'.bin')==raw(disk,docs+'reply%d.bin'%i)==b,'reply')
    need(raw(disk,docs+'request%d.bin'%i)==b[:24],'request')
    phase,pid,seed,error,value,version,peer,serial,answer=struct.unpack('<9I',b)
    need(phase==i and seed==struct.unpack_from('<I',(w/'seed.bin').read_bytes(),4*i)[0],'challenge')
    tag='a1' if i==0 else 'a2'
    need(version==int(tag[1]),'reader version')
    need(peer==service and peer!=pid and serial==[1,2,1,2,3,1][i],'service continuity')
    need('W8_TASK pid='+num(pid)+' owner='+fixture[tag]['product']+' generation=' in segment,'A task')
    need(error==(126 if i==2 else 0),'missing dependency')
    expected=((seed*2654435761+1)&0xffffffff)^fixture[tag]['salt']
    need(value==(0 if i==2 else expected),'DLL result')
    expected_response=((seed*314159+value)&0xffffffff)^error^pid^peer^serial^fixture['b']['salt']
    need(answer==expected_response,'peer computation')
    need('M142_ROOT_EXIT pid='+num(pid)+' code='+num(error) in segment,'reader exit')
    if not error:need('PE source path: '+root(tag)+'sample.dll' in d[label]['worker'],'module path')
    return dict(phase=label,version=version,pid=pid,service=peer,serial=serial,seed=seed,error=error,value=value,answer=answer,sha256=sha(b))
def verify(d,logs,binaries):
    need(d['iso']==base['iso']==pin['iso'] and d['build']==base['build']==pin['build'],'media')
    need(d['proof']['source_sha256']==d['proof']['clone_sha256']==base['disk'],'clone')
    for log in logs:
        healthy(log)
        need('W8_SERVICE_STOP_TIMEOUT' not in log,'service timeout')
    need('M6_INSTALL_PASS' in logs[0],'installation')
    before=d['before']
    seed=(w/'seed.bin').read_bytes()
    present(before,docs+'seed.bin',sha(seed))
    absent(before,docs+'mydata.bin')
    need(len(set(struct.unpack('<8I',seed)))==8,'distinct challenges')
    for key,app in fixture.items():
        absent(before,root(key)[:-1])
        need(app['sha256']==sha((w/'inputs'/(key+'.msi')).read_bytes()),'package bytes')
        present(before,'/Users/Owner/Downloads/'+key+'.msi',app['sha256'])
    need(len({fixture[k]['product'] for k in ('a1','a2','a3')})==1 and root('b')!=root('a1'),'same product')
    need(len({fixture[k]['files']['sample.dll'] for k in ('a1','a2','a3')})==3,'distinct DLLs')
    first=d['boot1-end']['hashes'].copy()
    first.pop(root('a2')+'sample.dll')
    need(first==d['missing']['hashes'],'only managed DLL removed')
    installed(d['missing'],'a2',True)
    observations={}
    checks={}
    previous={}
    version=None
    peer=False
    missing=False
    def committed(disk):
        if version:
            result_header=installed(disk,version,missing)
            need(checks.setdefault(version,result_header)==result_header,'package changed')
        if peer:
            peer_header=installed(disk,'b')
            need(checks.setdefault('b',peer_header)==peer_header,'B package changed')
        for path,b in previous.items():need(raw(disk,path)==b,'persisted data')
    for boot,labels in enumerate(jobs,1):
        log=logs[boot]
        need('M7_DESKTOP_READY build='+pin['build'] in log,'desktop')
        need(log.count('M8_JOB_FAILED')==(2 if boot==2 else 0),'failures')
        need(log.count('M8_JOB_DONE')==len(labels)-(2 if boot==2 else 0),'jobs')
        end=0
        service=0
        live={}
        if boot==2:missing=True
        committed(d['boot%d-begin'%boot])
        for label in labels:
            row=d[label]
            disk=row['disk']
            need(row['boot']==boot and end<=row['start']<row['end']<=len(log),'interval')
            end=row['end']
            segment=log[row['start']:end]
            need(row['liveBefore']==live,'service before')
            if label.startswith('start'):
                match=re.findall('W8_SERVICE_STATUS pid=(0x[0-9a-f]{16}) state='+num(4)+' error='+num(0),segment)
                need(len(match)==1,'start event')
                service=int(match[0],16)
                live=row['liveAfter']
                need(len(live)==1 and '0' not in live,'service slot')
                need('M142_CHILD_CREATED command='+num(3)+' pid='+num(service) in segment,'service child')
            elif label.startswith('stop'):
                need('W8_SERVICE_STATUS pid='+num(service)+' state='+num(1)+' error='+num(0) in segment,'stop event')
                need('M142_CHILD_EXIT pid='+num(service)+' code='+num(0) in segment,'service exit')
                live={}
            need(live==row['liveAfter'],'service after')
            if label=='install-a1':version='a1'
            if label=='install-b':peer=True
            if label=='update':version='a2'
            if label=='repair':missing=False
            if label=='reject':
                staged=row['staged']
                need(row['start']<row['at']<row['end'],'staged interval')
                need(all(row['slotsDuring'].get(k)==v for k,v in live.items()),'staged service')
                need(installed(staged,'a2',False,True)==checks['a2'],'previous version during failure')
                need(installed(staged,'b')==checks['b'],'peer during failure')
                for leaf in ('measure.exe','sample.dll'):
                    present(staged,root('a2')+'.EngacerMSI/maintenance/'+leaf,fixture['a3']['files'][leaf])
                need('M8_JOB_FAILED code='+num(13) in segment,'bad cabinet error')
            elif label=='damaged':need('M8_JOB_FAILED code='+num(126) in segment,'missing DLL error')
            else:need('M8_JOB_DONE code='+num(0) in segment,'job status')
            if label in steps:
                i=steps.index(label)
                observations[label]=result(d,label,i,segment,service,binaries)
                if i==0:previous[docs+'mydata.bin']=seed
                for f in ('request','reply','result'):
                    path=docs+f+str(i)+'.bin'
                    absent(before,path)
                    previous[path]=raw(disk,path)
            committed(disk)
        committed(d['boot%d-end'%boot])
    return {**observations,'headers':checks,'staged':fixture['a3']['files']['sample.dll']}

if __name__=='__main__':
    d=read('trial/observation.json')
    logs=[text('base/install.log')]+[text('trial/boot%d.log'%i) for i in (1,2,3,4)]
    blobs={x.stem:x.read_bytes() for x in (w/'trial').glob('*.bin')}
    print(json.dumps(verify(d,logs,blobs),indent=2))
    changes=[]
    def reject(label,d=d,logs=logs,binaries=blobs):
        try:verify(d,logs,binaries)
        except ValueError as e:changes.append((label,str(e)));return
        raise RuntimeError('accepted '+label)
    for i,phase in enumerate(steps):
        for index,label in [(4,'DLL'),(5,'version'),(6,'service'),(7,'serial'),(8,'answer')]:
            key='result'+str(i)
            altered=bytearray(blobs[key]);altered[4*index]^=1
            fake=copy.deepcopy(d)
            for f in ('request','reply','result'):
                row=fake[phase]['disk']['hashes'][docs+f+str(i)+'.bin']
                data=altered[:24] if f=='request' else altered
                row.update(sha256=sha(data),hex=data.hex())
            reject(phase+' '+label,d=fake,binaries={**blobs,key:bytes(altered)})
    reject('1117',logs=[*logs[:-1],logs[-1]+'\nERROR 1117\n'])
    fake=copy.deepcopy(d)
    fake['reject']['staged']['hashes'][root('a2')+'.EngacerMSI/maintenance/sample.dll']['sha256']='changed'
    reject('staged payload',d=fake)
    fake=copy.deepcopy(d)
    fake['repair']['disk']['hashes'][root('a2')+'sample.dll']['sha256']='changed'
    reject('failed repair',d=fake)
    fake=copy.deepcopy(d)
    fake['reject']['disk']['hashes'][root('a2')+'.EngacerMSI/source.msi']['sha256']=fixture['a3']['sha256']
    reject('wrong cached package',d=fake)
    fake=copy.deepcopy(d)
    fake['update']['liveAfter']={}
    reject('service lost',d=fake)
    fake=copy.deepcopy(d)
    fake['boot4-end']['hashes'][docs+'mydata.bin']['sha256']='changed'
    reject('cold-boot persistence',d=fake)
    reject('ISO',d={**d,'iso':'invalid'})
    print('Rejected',len(changes),'changes')
    for label,reason in changes:print(label,reason)

