"""Verify independent X28 observations, including disk bytes, process identities and failure controls."""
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
root='/Applications/Windows/'+fixture['product']+'/'
def healthy(log):
    need("ENGINE_OS_KERNEL_ENTRY build="+pin["build"] in log,"boot")
    need(not re.search(r"KERNEL_PANIC|QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE|\b1117\b|M8_PROCESS_FAULT",log,re.I),"health")
def absent(disk,path):
    need(not any(x==path or x.startswith(path+'/') for x in disk['files']+list(disk['hashes'])),'unexpected '+path)
def present(disk,path,digest):
    need(path in disk['files'] and disk['hashes'].get(path,{}).get('sha256')==digest,'missing/changed '+path)
def installed(disk):
    for f,digest in fixture['files'].items():present(disk,root+f,digest)
    present(disk,root+'.EngacerMSI/source.msi',fixture['sha256'])
    need(root+'product.bin' in disk['files'],'registration')
def values(blob,names):
    fields=names.split()
    need(len(blob)==len(fields)*4,'record width')
    return dict(zip(fields,struct.unpack('<%dI'%len(fields),blob)))
def identity(raw,bits):
    child=96-bits
    p=values(raw['parent'+str(bits)],'bits pid input writer reader output private end flag0 flag1 flag2 flag3 flag4 flag5 child tx rx broken reason got elapsed wait code sentinel')
    c=values(raw['child'+str(child)],'bits pid input output error private readFlags writeFlags rx tx denied error1 n1 value1 stale error2 n2 value2')
    need(p['bits']==bits and c['bits']==child,'bitness')
    need(p['pid'] and c['pid'] and p['pid']!=c['pid'] and c['pid']==p['child'],'PID')
    tokens=[p[k] for k in ('input','writer','reader','output','private','end')]
    need(len(set(tokens))==6 and all(tokens),'six distinct handles')
    need([p['flag'+str(i)] for i in range(6)]==[1,0,0,1,0,0],'inheritance list')
    need(c['input']==p['input'] and c['error']==c['output']==p['output'] and c['private']==p['private'],'shared values')
    need(c['readFlags']==c['writeFlags']==1,'child flags')
    need(c['denied']==0 and c['error1']==6 and c['n1']==0 and c['value1']==0x6c,'non-inherited read')
    need(c['stale']==0 and c['error2']==6 and c['n2']==0 and c['value2']==0x6c,'closed read')
    need(p['sentinel']==0xd5,'private byte')
    need(p['wait']==0 and p['code']==61,'exit')
    need(not p['broken'] and p['reason']==109 and p['got']==0,'EOF')
    need(0<p['elapsed']<5000,'wake delay')
    need(p['rx']>=3 and c['rx']>=3 and p['tx'] and c['tx'],'transfers')
    seed=(w/f'seed{bits}.bin').read_bytes()
    need(len(seed)==8327 and fixture['cases'][str(bits)]['sha256']==sha(seed),'challenge')
    need(seed==raw['arrival'+str(child)]==raw['reply'+str(bits)],'round trip')
    return dict(parent=p,child=c,sha256=sha(seed),size=len(seed))
def verify(d,logs,raw):
    need(fixture['arch']=='x64;1033' and set(fixture['files'])=={'child 32.exe','child 64.exe','parent32.exe','parent64.exe'},'fixtures')
    need(d["iso"]==base['iso']==pin["iso"] and d["build"]==base['build']==pin["build"],"media")
    need(d["proof"]["source_sha256"]==d["proof"]["clone_sha256"]==base["disk"],"clone")
    healthy(logs[0])
    need('M6_INSTALL_PASS' in logs[0],'installation')
    absent(d['before'],root[:-1])
    present(d['before'],'/Users/Owner/Downloads/mixed.msi',fixture['sha256'])
    absent(d['review-mixed']['disk'],root[:-1])
    installed(d['install-mixed']['disk'])
    seen={}
    observed={}
    for boot,jobs in enumerate((['review-mixed','install-mixed','parent64'],['parent32'],[]),1):
        log=logs[boot]
        healthy(log)
        need('M7_DESKTOP_READY build='+pin['build'] in log,'desktop')
        need('M8_JOB_FAILED' not in log and log.count('M8_JOB_DONE')==len(jobs),'job count')
        need(log.count('M142_CHILD_CREATED')==log.count('M142_CHILD_EXIT')==int(bool(jobs)),'child count')
        tag='boot'+str(boot)
        def unchanged(disk):
            for path,b in seen.items():present(disk,path,sha(b))
            for n,case in fixture['cases'].items():
                present(disk,docs+'seed'+n+'.dat',case['sha256'])
        first=d[tag+'-begin']
        unchanged(first)
        if boot>1:installed(first)
        end=0
        for key in jobs:
            row=d[key]
            need(row['boot']==boot and end<=row['start']<row['end']<=len(log),'interval')
            end=row['end']
            segment=log[row['start']:end]
            need(segment.count('M8_JOB_DONE code='+num(0))==1 and segment.count('M8_CPL3_CREATED')==1,'job')
            unchanged(row['disk'])
            if not key.startswith('parent'):continue
            bits=int(key[-2:])
            installed(row['disk'])
            tree=identity(raw,bits)
            observed[key]=tree
            p=tree['parent']
            for name in (key,'reply'+str(bits),'child'+str(96-bits),'arrival'+str(96-bits)):
                path=docs+name+'.bin'
                absent(d['before'],path)
                absent(first,path)
                if boot==1:absent(d['install-mixed']['disk'],path)
                seen[path]=raw[name]
                need(row['disk']['hashes'][path]['hex']==seen[path].hex(),'disk bytes')
            unchanged(row['disk'])
            order=['M8_CPL3_CREATED command='+num(3)+' pid='+num(p['pid']),
                   'W8_TASK pid='+num(p['pid'])+' owner='+fixture['product']+' generation=',
                   'M142_CHILD_CREATED command='+num(3)+' pid='+num(p['child']),
                   'W8_PROCESS_CREATE parent='+num(p['pid'])+' child='+num(p['child'])+' machine='+('i386' if bits==64 else 'amd64'),
                   'M142_CHILD_EXIT pid='+num(p['child'])+' code='+num(p['code']),
                   'M142_ROOT_EXIT pid='+num(p['pid'])+' code='+num(0),'M8_JOB_DONE code='+num(0)]
            pos=0
            for event in order:
                idx=segment.find(event,pos)
                need(idx>=pos,'missing or unordered '+event)
                pos=idx+len(event)
            line='Pipe reply 8327 bytes. EOF error=%08x wait_ms=%08x'%(p['reason'],p['elapsed'])
            need(line in row['worker'],'parent console')
        installed(d[tag+'-end'])
        unchanged(d[tag+'-end'])
    need(len(set(t['sha256'] for t in observed.values()))==2 and len(seen)==8,'distinct results')
    return observed
if __name__=='__main__':
    d=read('trial/observation.json')
    logs=[text('base/install.log')]+[text('trial/boot%d.log'%i) for i in (1,2,3)]
    raw={x.stem:x.read_bytes() for x in (w/'trial').glob('*.bin')}
    trees=verify(d,logs,raw)
    print(json.dumps(trees,indent=2))
    changes=[]
    def reject(label,d=d,logs=logs,raw=raw):
        try:verify(d,logs,raw)
        except ValueError as e:changes.append((label,str(e)));return
        raise RuntimeError('accepted '+label)
    for bits in ('32','64'):
        for role,offset,label in [('parent',32,'flags'),('parent',72,'broken pipe'),('parent',80,'timing'),('child',8,'handle'),('child',44,'unshared'),('child',64,'closed count'),('arrival',0,'input'),('reply',8326,'output')]:
            key=role+bits
            altered=bytearray(raw[key])
            altered[offset]^=1
            if label=='timing':struct.pack_into('<I',altered,offset,6000)
            reject(key+' '+label,raw={**raw,key:bytes(altered)})
    reject('1117',logs=[*logs[:-1],logs[-1]+'\nERROR 1117\n'])
    reject('serial process',logs=[logs[0],logs[1].replace('M142_CHILD_EXIT','dropped'),*logs[2:]])
    altered=copy.deepcopy(d)
    altered['boot3-end']['hashes'].pop(docs+'parent32.bin')
    reject('cold-boot persistence',d=altered)
    reject('ISO',d={**d,'iso':'invalid'})
    print('Rejected',len(changes),'changes')
    for label,reason in changes:print(label,reason)

