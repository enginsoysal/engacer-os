"""Verify independent X34 observations, including disk bytes, process identities and failure controls."""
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
import random
root='/Applications/Windows/'+fixture['product']
meta=root+'/.EngacerMSI/'
counter='/Data/Windows/InstallGenerations/'+fixture['product']
source='/Users/Owner/Downloads/meter.msi'
prefix=docs+'Recovered applications/'+fixture['product']
seed=(w/'seed.bin').read_bytes()
markers={'writing':'staging.bin','promoting':'transaction.bin','ready':'finalize.bin'}
def plain(b):return b.split(b'\0',1)[0].decode('ascii')
def raw(disk,path):
    b=bytes.fromhex(disk['hashes'][path]['hex'])
    present(disk,path,sha(b))
    need(len(b)==disk['hashes'][path]['size'],'length')
    return b
def listing(disk,path):
    return {f[len(path):]:disk['hashes'].get(f,{}).get('sha256') for f in disk['files'] if f==path or f.startswith(path+'/')}
def journal(b,expected,intent=False):
    need(struct.unpack_from('<QII',b)==(0x314e58544d474e45,1,len(b)),'transaction header')
    need(sha(b[:72]+bytes(32)+b[104:])==b[72:104].hex(),'transaction checksum')
    need(b[40:72].hex()==fixture['sha256'] and plain(b[104:144])==fixture['product'] and plain(b[144:400])=='/Users/Owner','identity')
    need(plain(b[752:784])==fixture['version'],'version')
    need(struct.unpack_from('<Q',b,920)[0]==expected,'counter binding')
    at=1024
    records=0
    files={}
    while at<len(b):
        kind,n=struct.unpack_from('<II',b,at)
        need(8<=n<=len(b)-at and n%8==0,'record shape')
        if kind==1:
            name=plain(b[at+8:at+264])
            need(name not in files and n==312,'file record')
            files[name]=b[at+264:at+296].hex()
        records+=1
        at+=n
    need(struct.unpack_from('<II',b,16)==(records,len(files)),'record count')
    need(files==({} if intent else {**fixture['files'],'.EngacerMSI/source.msi':fixture['sha256']}),'file hashes in journal')
    return sha(b)
def installed(disk,expected):
    need(int.from_bytes(raw(disk,counter),'little')==expected,'generation')
    for f,digest in fixture['files'].items():present(disk,root+'/'+f,digest)
    present(disk,meta+'source.msi',fixture['sha256'])
    for f in markers.values():absent(disk,meta+f)
    need(not any(k.startswith(meta+'stage/') for k in disk['files']),'residual staged data')
    return journal(raw(disk,root+'/product.bin'),expected)
def compute():
    total=int.from_bytes(seed,'little')
    for i in range(20):
        f='part%02d.bin'%i
        b=random.Random(str(fixture['salt'])+f).randbytes(16384)
        need(sha(b)==fixture['files'][f],'data file')
        for x in b:total=((total^x)*16777619)&0xffffffff
    return total
def verify(d,logs,orig,report):
    phase=d['phase']
    marker=markers[phase]
    need(d['iso']==base['iso']==pin['iso'] and d['build']==base['build']==pin['build'],'media')
    need(d['proof']['source_sha256']==d['proof']['clone_sha256']==base['disk'],'clone')
    for log in logs:
        healthy(log)
        need('M8_JOB_FAILED' not in log,'job error')
    need('M6_INSTALL_PASS' in logs[0],'installation')
    for log in logs[1:]:need('M7_DESKTOP_READY build='+pin['build'] in log,'desktop')
    need(d['status']['running']==False and d['exit']!=0,'hard cut')
    need(d['paused']==d['afterCut']==d['boot1-end'],'post-cut contents')
    need(d['cutSha']==d['restartSha'] and len(d['cutSha'])==64,'same reboot disk')
    absent(d['before'],root)
    absent(d['review']['disk'],root)
    allpoints=[d[k] for k in ('before','boot1-begin','afterCut','boot2-begin','boot2-end','boot3-begin','boot3-end')]
    allpoints.extend(v['disk'] for v in d.values() if isinstance(v,dict) and 'disk' in v)
    for point in allpoints:
        present(point,source,fixture['sha256'])
        need(raw(point,docs+'seed.bin')==seed,'user document')
    log=logs[1]
    need(log.count('M8_JOB_DONE')==1,'review count')
    active=log[d['installStart']:]
    created=re.findall('M8_CPL3_CREATED command='+num(2)+' pid=(0x[0-9a-f]{16})',active)
    need(len(created)==1 and 'M142_ROOT_EXIT' not in active and 'M8_JOB_' not in active,'interrupted job')
    need(('MSI_COMMIT_READY pid=' in active)==(phase=='ready'),'commit boundary')
    if phase=='ready':need('MSI_COMMIT_READY pid='+created[0] in active,'ready process')
    paused=d['afterCut']
    absent(paused,root+'/product.bin')
    present(paused,meta+'source.msi',fixture['sha256'])
    need(int.from_bytes(raw(paused,counter),'little')==1,'first generation')
    need(listing(paused,root)==listing(d['boot2-begin'],root),'cold interrupted state')
    need([k for k in markers.values() if meta+k in paused['files']]==[marker],'phase')
    need(orig==raw(paused,meta+marker),'journal bytes')
    digest=journal(orig,1,phase=='writing')
    staged=[r['sha256'] for p,r in paused['hashes'].items() if p.startswith(meta+'stage/')]
    promoted=[]
    for f,h in fixture['files'].items():
        if root+'/'+f in paused['files']:
            present(paused,root+'/'+f,h)
            promoted.append(h)
    observed=staged+promoted
    need(len(set(observed))==len(observed) and set(observed)<=set(fixture['files'].values()),'staged payloads')
    n=len(fixture['files'])
    need((0<len(staged)<n and not promoted) if phase=='writing' else (len(observed)==n and (len(promoted)==n if phase=='ready' else 0<len(promoted)<n)),'partial publication')
    need(d['catalog'][-1]==dict(staged=len(staged),promoted=len(promoted),generation=paused['generation'],marker=[marker]),'catalog')
    io={item['label']:item for item in d['io']}
    need(len(io)==7 and all(io[a]['clock']<io[b]['clock'] for a,b in [('before-install','paused'),('boot2-begin','boot2-end')]),'io timeline')
    for sample in io.values():
        stats=sample['stats']
        need(not any(v for k,v in stats.items() if k.startswith(('failed_','invalid_'))),'device error')
    before=io['before-install']['stats']
    stop=io['paused']['stats']
    need(stop['wr_bytes']>before['wr_bytes'] and stop['wr_operations']>before['wr_operations'],'no writes')
    need(12002 in d['selected'],'recovery control')
    last=0
    for label in (['lookup'] if 'lookup' in d else [])+['recover']+([] if phase=='ready' else ['reviewAgain','retry'])+['launch']:
        row=d[label]
        need(row['boot']==2 and last<=row['start']<row['end']<=len(logs[2]),'job order')
        last=row['end']
        segment=logs[2][row['start']:row['end']]
        command={'recover':4,'retry':2,'launch':3}.get(label,1)
        need('M8_CPL3_CREATED command='+num(command) in segment and segment.count('M8_JOB_DONE code='+num(0))==1,'action '+label)
    generation=1 if phase=='ready' else 2
    recovered=d['recover']['disk']
    if phase=='ready':
        need('retry' not in d and installed(recovered,1)==digest,'resumed unchanged receipt')
    else:
        absent(recovered,root)
        need(int.from_bytes(raw(recovered,counter),'little')==1,'counter before retry')
        need('retry' in d and 'MSI_COMMIT_READY pid=' in logs[2],'retry boundary')
        if phase=='writing':
            saved=prefix+'-0000000000000001'
            need(listing(recovered,saved)==listing(paused,root),'saved interrupted tree')
            need(listing(d['boot3-end'],saved)==listing(paused,root),'saved after cold boot')
    installed_disk=d['retry']['disk'] if phase!='ready' else recovered
    published=installed(installed_disk,generation)
    absent(installed_disk,docs+'result.bin')
    for point in (d['launch']['disk'],d['boot2-end'],d['boot3-begin'],d['boot3-end']):
        need(installed(point,generation)==published,'changed installed transaction')
        need(raw(point,docs+'result.bin')==report,'persistent output')
    pid,bits,challenge,count,result=struct.unpack('<5I',report)
    need(bits==64 and challenge==int.from_bytes(seed,'little') and count==20 and result==compute(),'runtime result')
    need('W8_TASK pid='+num(pid)+' owner='+fixture['product']+' generation='+num(generation) in segment,'owner')
    need('M142_ROOT_EXIT pid='+num(pid)+' code='+num(0) in segment,'exit')
    return dict(marker=marker,staged=len(staged),promoted=len(promoted),journal=digest,cut=d['cutSha'],generation=generation,published=published,result=result,writeBytes=stop['wr_bytes']-before['wr_bytes'])

if __name__=='__main__':
    need(sha((w/'inputs/meter.msi').read_bytes())==fixture['sha256'],'original installer')
    results={}
    changes=[]
    for phase,marker in markers.items():
        d=read('trial/'+phase+'.json')
        logs=[text('base/install.log')]+[text('trial/'+phase+'-boot%d.log'%i) for i in (1,2,3)]
        orig=(w/'trial'/(phase+'-'+marker)).read_bytes()
        report=(w/'trial'/(phase+'-result.bin')).read_bytes()
        results[phase]=verify(d,logs,orig,report)
        def reject(label,d=d,logs=logs,orig=orig,report=report):
            try:verify(d,logs,orig,report)
            except ValueError as e:changes.append((phase,label,str(e)));return
            raise RuntimeError('accepted '+label)
        reject('ISO',d={**d,'iso':'wrong'})
        reject('1117',logs=[*logs[:-1],logs[-1]+'\nERROR 1117\n'])
        reject('published before cut',logs=[logs[0],logs[1]+'\nM8_JOB_DONE code='+num(0),*logs[2:]])
        reject('no kill',d={**d,'exit':0})
        reject('wrong reboot disk',d={**d,'restartSha':'wrong'})
        reject('journal byte',orig=orig[:-1]+bytes([orig[-1]^1]))
        altered=copy.deepcopy(d)
        altered['catalog'][-1]['promoted']+=1
        reject('phase count',d=altered)
        altered=copy.deepcopy(d)
        altered['io'][2]['stats']['failed_wr_operations']=1
        reject('failed write',d=altered)
        altered=copy.deepcopy(d)
        altered['boot3-end']['hashes'][root+'/measure.exe']['sha256']='changed'
        reject('payload',d=altered)
        altered=copy.deepcopy(d)
        altered['boot3-end']['hashes'][docs+'seed.bin']['sha256']='changed'
        reject('user document',d=altered)
        altered=copy.deepcopy(d)
        fake=report[:-1]+bytes([report[-1]^1])
        for point in (altered['launch']['disk'],altered['boot2-end'],altered['boot3-begin'],altered['boot3-end']):
            point['hashes'][docs+'result.bin'].update(sha256=sha(fake),hex=fake.hex())
        reject('computed response',d=altered,report=fake)
    print(json.dumps(results,indent=2))
    print('Rejected',len(changes),'changes')
    for phase,label,reason in changes:print(phase,label,reason)

