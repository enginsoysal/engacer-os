"""X36.3 Unicode diagnostic evidence. No browser installation or working import is asserted."""
from pathlib import Path
import copy,hashlib,json,re,struct,sys
w=Path(__file__).resolve().parent
def read(n):return json.loads((w/n).read_text(encoding="utf-8-sig"))
def text(n):return (w/n).read_text(encoding='utf8')
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
def num(x):return f'0x{x:016x}'
pin=read("pin.json")
case=read("fixtures.json")['reader']
base=read("base/base.json")
vendor=read("firefox-vendor.json")
sig=read("vendor-check.json")
meta=read("input.json")
docs='/Users/Owner/Documents/'
inputpath=docs+'input.msi'
report=docs+'report.bin'
package='/Users/Owner/Downloads/reader.msi'
root='/Applications/Windows/'+case['product']+'/'
def healthy(log):
    need("ENGINE_OS_KERNEL_ENTRY build="+pin["build"] in log,"boot")
    need(not re.search(r"KERNEL_PANIC|QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE|\b1117\b|M8_PROCESS_FAULT",log,re.I),"health")
def present(disk,path,digest):
    need(path in disk['files'] and disk['hashes'].get(path,{}).get('sha256')==digest,'missing/changed '+path)
def absent(disk,path):need(path not in disk['files'] and path not in disk['hashes'],'unexpected '+path)
locks=read('locks.json')|read('utf.json')|read('wide.json')|read('scalar.json')
def field(b):
    value,sep,pad=b.partition(b'\0')
    need(sep and not any(pad) and all(32<=c<127 for c in value),'terminated ASCII')
    return value.decode('ascii'),pad.rstrip(b'\0').hex()
def decode(blob,k):
    need(len(blob)==588,'length')
    version,reason,steps,reads,writes,size,image,entry=struct.unpack_from('<8I',blob)
    need(version==5 and reason==(1 if k=='valid' else 3 if k in ('static','dynamic') else 7),'reason')
    need(steps>0 and reads>0 and (writes>0 or (k=='static' and steps==2)),'progress')
    src=meta if k=='valid' else locks[k]
    need(size==src['length'] and image==src['image'] and entry==src['entry'],'source fields')
    fields=[field(blob[i:i+128]) for i in [32,160,288,416]]
    dll,name,module,request=[r[0] for r in fields]
    tails=[r[1] for r in fields]
    loads,found,released,*other=struct.unpack_from('<11I',blob,544)
    calls=other[:5]
    exitcode,conversions,errors=other[5:]
    need((loads,found,released)==((0,0,0) if k.endswith('static') else (1,1,1)),'load and release')
    need(module.lower()==('' if k.endswith('static') else 'kernel32.dll'),'target module')
    if k=='valid':
        need(dll.lower()=='kernel32.dll' and name=='GetProcAddress' and request=='AreFileApisANSI','vendor lookup')
        need(any(x['dll'].lower()==dll.lower() and name in x['names'] for x in meta['imports']),'unrecognized import')
        need(calls==[0]*5 and not exitcode and conversions==errors==0,'no vendor lock calls')
    elif k in ('static','dynamic'):
        need(not dll and not name and not exitcode and not conversions and calls==[0]*5,'reported interpreter exception')
        need(request==('' if k=='static' else ('GetTickCount' if version==6 else 'GetLastError')) and errors==(2 if version==6 else 0),'exception stage')
    else:
        need(src['imports']==(['ExitProcess','GetLastError','WideCharToMultiByte'] if k.endswith('static') else ['ExitProcess','GetProcAddress','LoadLibraryA']),'static imports')
        need(not dll and not name and exitcode==src['exit'],'propagated test code')
        if k=='lock':
            need(request=='DeleteCriticalSection' and calls==[1,1,1,2,1] and 80<=exitcode<=169 and conversions==errors==0,'critical section lifecycle')
        elif k in ('scalar-static','scalar-dynamic'):
            need(request==('' if k.endswith('static') else 'GetLastError') and 80<=exitcode<=133 and calls==[0]*5 and (conversions,errors)==(5,2),'wide conversion checks')
        else:
            need(request=='GetLastError' and 20<=exitcode<=79 and calls==[0]*5 and (conversions,errors)==(3,1),'conversion checks')
    return dict(version=version,reason=reason,steps=steps,reads=reads,writes=writes,length=size,image=image,entry=entry,dll=dll,name=name,module=module,request=request,postNulTailsHex=tails,loads=loads,found=found,released=released,calls=calls,exit=exitcode,conversions=conversions,errorQueries=errors,sha256=sha(blob))
def verify(d,log,blob,k):
    healthy(log)
    need(d['iso']==base['iso']==pin['iso']=='094d2827d9e2c3f53cf40e832f94bcda8201a1a128ca66b000d889f9e82e5928','media')
    need(d['build']==base['build']==pin['build']=='1882a2ed05b8f27211d8ab9bdc65c82e','build')
    need(pin['commit']=='e54a5e430a047311fd659231b88c86632b0bee1c','source')
    need(d['proof']['source_sha256']==d['proof']['clone_sha256']==base['disk'],'clone')
    need(sig['status']=='Valid' and sig['certificate']==vendor['certificate'] and sig['signer']==vendor['signer'],'publisher')
    need(sig['sha512']==vendor['line'].split()[0] and sig['sha256']==vendor['sha256']==meta['msi']=='6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681','input digest')
    need(meta['machine']==332 and meta['magic']==267 and meta['stream']=='Binary.WrappedExe' and meta['sha256']=='a33f62ee551ff8308edee0eb4078a14e3190d6da230c735317b1f390662c1816','PE32 helper')
    worker=read("worker.json")
    need(worker['sha256']==case['files']['reader.exe']=='a1e1f0afe84dde020cca92dfd2e972f3e882478a470892e6ee9ab5f312d0556b' and worker['bytes']==142336,'worker hash')
    need(pin["checkoutHead"]=="3dc039367a70109a3465591f798cd7ca65666fdc",'checkout provenance')
    need(case['arch']=='x64;1033' and list(case['files'])==['reader.exe'],'x64 worker')
    before=d['before']
    need(set(before['files'])==set(base['files'])|{package,inputpath},'clean inputs')
    need(not any(x.lower().startswith('/applications/windows/') for x in before['files']),'preexisting Windows products')
    need('M7_DESKTOP_READY build='+pin['build'] in log,'desktop')
    need(log.count('M8_JOB_FAILED')==1 and log.count('M8_JOB_DONE')==2,'jobs')
    end=0
    code=50 if k in ('valid','static','dynamic') else locks[k]['exit']
    for label in ('review-reader','install-reader','run'):
        row=d[label]
        need(row['boot']==1 and end<=row['start']<row['end']<=len(log),'interval')
        end=row['end']
        segment=log[row['start']:end]
        if label!='run':
            need('M8_JOB_DONE code='+num(0) in segment,'worker deployment')
            absent(row['disk'],report)
        else:
            need('M8_JOB_FAILED code='+num(code) in segment,'worker did not fail as expected')
            task=re.search(r'W8_TASK pid=(0x[0-9a-f]+) owner='+re.escape(case['product'])+' generation='+num(1),segment)
            need(task and 'M142_ROOT_EXIT pid='+task[1]+' code='+num(code) in segment,'exit and owner')
            need('PE source path: '+root+'reader.exe' in row['worker'],'worker')
    for disk in (before,d['boot1-begin'],d['review-reader']['disk'],d['install-reader']['disk'],d['run']['disk'],d['boot1-end']):
        present(disk,inputpath,meta['msi'] if k=='valid' else locks[k]['msi'])
        present(disk,package,case['sha256'])
        need(disk['hashes'][inputpath]['size']==(sig['bytes'] if k=='valid' else locks[k]['bytes']),'length of input')
        need(not any(p.startswith('/Applications/Windows/') and p!=root[:-1] and not p.startswith(root) for p in disk['files']),'unexpected installed application')
    absent(before,report)
    for disk in (d['install-reader']['disk'],d['run']['disk'],d['boot1-end']):
        present(disk,root+'reader.exe',case['files']['reader.exe'])
        present(disk,root+'.EngacerMSI/source.msi',case['sha256'])
    for disk in (d['run']['disk'],d['boot1-end']):
        present(disk,report,sha(blob))
        need(disk['hashes'][report]['hex']==blob.hex(),'raw bytes')
    return dict(pid=int(task[1],16),code=code,report=decode(blob,k))
def load(name):
    d=read(name+'/observation.json');log=text(name+'/boot1.log')
    f=w/name/'report.bin'
    return d,log,f.read_bytes() if f.exists() else b''
if __name__=='__main__':
    ref=read('reference.json')
    need(ref['0']['count']==12 and ref['11']['count']==0 and ref['11']['error']==122,'Windows UTF8 sizes')
    need(ref['12']['output']=='41c3a9e282acf09f9a802100','Windows UTF8 bytes')
    need(ref['legacy']['output']=='80e92100' and ref['legacy']['usedDefault']==1,'Windows CP1252 bytes')
    need(ref['malformed_size_flags_0']['count']==4 and ref['malformed_flags_0']['output']=='efbfbd41' and ref['malformed_size_flags_128']['error']==1113,'known difference on malformed UTF16')
    need(locks['static']['exit']!=locks['dynamic']['exit'],'distinct fixture codes')
    for k in ('static','dynamic'):
        a,b=locks[k],locks['scalar-'+k]
        need(a['imports']==b['imports'] and a['binary']!=b['binary'] and a.get('seed',a.get('exit'))==b.get('seed',b.get('exit')),'independent scalar variant')
    healthy(text('base/install.log'))
    need('M6_INSTALL_PASS' in text('base/install.log'),'installation')
    obs={k:load(k) for k in ('valid','lock','utf','dynamic','static','scalar-static','scalar-dynamic')}
    for k,(obsdata,_,_) in obs.items():
        staged=read(k+'/staged.json')
        need(all(obsdata.get(field)==staged.get(field) for field in ('iso','build','before','proof')),'staging evidence')
    results={k:verify(*v,k) for k,v in obs.items()}
    print(json.dumps(dict(media=pin,results=results,io1117=0),indent=2))
    changes=0
    for k,(d,log,blob) in obs.items():
        for i in range(len(blob)//4):
            altered=bytearray(blob)
            altered[i*4]^=1
            try:verify(d,log,altered,k)
            except ValueError:changes+=1
            else:raise RuntimeError('accepted changed word '+str(i))
        for i in [0,4,20,24,28,159,287,415,543,*range(544,588,4)]:
            altered=bytearray(blob)
            altered[i]^=1
            try:decode(altered,k)
            except ValueError:changes+=1
            else:raise RuntimeError('semantic alteration '+str(i))
        for label,mutate in [
            ('ISO',lambda a,b:a.update(iso='0'*64)),
            ('input substitution',lambda a,b:a['before']['hashes'][inputpath].update(sha256='0'*64)),
            ('worker substitution',lambda a,b:a['run']['disk']['hashes'][root+'reader.exe'].update(sha256='0'*64)),
            ('prior result',lambda a,b:a['before']['files'].append(report)),
            ('storage error',lambda a,b:b.append('ERROR_IO_DEVICE 1117')),
            ('extra product',lambda a,b:a['boot1-end']['files'].append('/Applications/Windows/Other/product.bin'))]:
            tmp=copy.deepcopy(d)
            extra=[];mutate(tmp,extra)
            try:verify(tmp,log+'\n'+'\n'.join(extra),blob,k)
            except ValueError:changes+=1
            else:raise RuntimeError(label)
        try:verify(d,log.replace('M8_JOB_FAILED','M8_JOB_DONE'),blob,k)
        except ValueError:changes+=1
        else:raise RuntimeError('false success '+k)
    print('Rejected',changes,'alterations, including one modified DWORD per report field position and storage error 1117.')


