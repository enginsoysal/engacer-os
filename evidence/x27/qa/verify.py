"""Verify independent X27 observations, including disk bytes, process identities and failure controls."""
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
def wide(raw):
    s=raw.decode('utf-16le')
    need('\0' in s and not s.partition('\0')[2].strip('\0'),'wide string')
    return s.partition('\0')[0]
def decode(p,c):
    need(len(p)==312 and len(c)==792,'record length')
    parent=dict(zip('bits pid created error handles child tid wait got code closed missing reason stale'.split(),struct.unpack_from('<14I',p)))
    parent['cwd']=wide(p[56:])
    child=dict(bits=struct.unpack_from('<I',c)[0],pid=struct.unpack_from('<I',c,4)[0],challenge=c[8:24].hex(),cwd=wide(c[24:280]),cmd=wide(c[280:]))
    return dict(parent=parent,child=child)
def identity(t,case,bits):
    p,c=t['parent'],t['child']
    need(p['bits']==bits and c['bits']==96-bits,'wrong direction')
    need(p['pid'] and c['pid'] and p['pid']!=c['pid'] and c['pid']==p['child'] and p['tid'],'PID')
    need(p['created']==1 and p['error']==0 and p['handles']==3,'create')
    need(p['closed']==3 and p['wait']==0 and p['got']==1,'wait/close')
    need(p['missing']==0 and p['reason']==2 and p['stale']==0,'missing child')
    need(p['cwd']==r'C:\Users\Owner\Documents' and c['cwd']==case['cwd'],'working directory')
    need(c['cmd']==case['cmd'],'command line')
    need(c['challenge']==case['challenge'] and p['code']==bytes.fromhex(case['challenge'])[0]!=0,'output/status')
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
    codes=set()
    for boot,jobs in enumerate((['review-mixed','install-mixed','parent64'],['parent32'],[]),1):
        log=logs[boot]
        healthy(log)
        need('M7_DESKTOP_READY build='+pin['build'] in log,'desktop')
        need('M8_JOB_FAILED' not in log and log.count('M8_JOB_DONE')==len(jobs),'job count')
        need(log.count('M142_CHILD_CREATED')==log.count('M142_CHILD_EXIT')==int(bool(jobs)),'child count')
        tag='boot'+str(boot)
        def unchanged(disk):
            for path,b in seen.items():present(disk,path,sha(b))
            present(disk,docs+'seed.dat',sha(bytes(16)))
            for case in fixture['cases'].values():
                folder=case['cwd'][2:].replace(chr(92),'/')+'/'
                present(disk,folder+'seed.dat',sha(bytes.fromhex(case['challenge'])))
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
            case=fixture['cases'][str(bits)]
            token=case['cwd'].rsplit(' ',1)[1]
            need(re.fullmatch('[a-f0-9]{10}',token) and case['cwd']==r'C:\Users\Owner\Documents\Run '+token,'random working directory')
            need(case['cmd']==f'"child {96-bits}.exe" "two words {token}" "" end','quoted arguments')
            need(case['missing']==f'"absent {token}.exe" "two words"','negative case')
            installed(row['disk'])
            parent=docs+key+'.bin'
            child=case['cwd'][2:].replace(chr(92),'/')+'/child.bin'
            for path in (parent,child):
                absent(d['before'],path)
                absent(first,path)
                if boot==1:absent(d['install-mixed']['disk'],path)
            pb=raw[key]
            cb=raw['child'+str(96-bits)]
            tree=decode(pb,cb)
            identity(tree,case,bits)
            observed[key]=tree
            p=tree['parent']
            codes.add(p['code'])
            seen.update({parent:pb,child:cb})
            unchanged(row['disk'])
            for path in (parent,child):need(row['disk']['hashes'][path]['hex']==seen[path].hex(),'disk bytes')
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
            line='Child pid=%08x exit=%08x missing error=00000002'%(p['child'],p['code'])
            need(line in row['worker'],'parent console')
        installed(d[tag+'-end'])
        unchanged(d[tag+'-end'])
    need(len(codes)==2 and len(seen)==4,'distinct results')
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
        for role,offset,label in [('parent',0,'bitness'),('parent',48,'error'),('parent',52,'stale handles'),('parent',36,'exit'),('child',4,'pid'),('child',8,'challenge'),('child',24,'cwd'),('child',280,'quotes')]:
            key=role+bits
            altered=bytearray(raw[key])
            altered[offset]^=1
            reject(key+' '+label,raw={**raw,key:bytes(altered)})
    reject('1117',logs=[*logs[:-1],logs[-1]+'\nERROR 1117\n'])
    reject('serial process',logs=[logs[0],logs[1].replace('M142_CHILD_EXIT','dropped'),*logs[2:]])
    altered=copy.deepcopy(d)
    altered['boot3-end']['hashes'].pop(docs+'parent32.bin')
    reject('cold-boot persistence',d=altered)
    reject('ISO',d={**d,'iso':'invalid'})
    print('Rejected',len(changes),'changes')
    for label,reason in changes:print(label,reason)


