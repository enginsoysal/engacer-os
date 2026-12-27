"""X36.2 follow-up diagnostic evidence. No browser installation or working import is asserted."""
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
def field(b):
    value,sep,pad=b.partition(b'\0')
    need(value and sep and not any(pad),'NUL-terminated field')
    return value.decode('ascii')
def decode(blob):
    need(len(blob)==556,'length')
    version,reason,steps,reads,writes,size,image,entry=struct.unpack_from('<8I',blob)
    need(version==2 and reason==1,'reason')
    need(steps>0 and reads>0 and writes>0,'progress')
    need(size==meta['length'] and image==meta['image'] and entry==meta['entry'],'source fields')
    dll=field(blob[32:160]);name=field(blob[160:288])
    module=field(blob[288:416]);request=field(blob[416:544])
    loads,found,released=struct.unpack_from('<3I',blob,544)
    need(loads>0 and released==loads and found in (0,1),'load and release')
    need(dll.lower()=='kernel32.dll' and name=='GetProcAddress','lookup stop')
    need(module.lower()=='kernel32.dll' and request=='LeaveCriticalSection' and (loads,found,released)==(1,1,1),'recorded lookup')
    need(all(32<=ord(c)<=126 for c in module+request),'call arguments')
    need(any(x['dll'].lower()==dll.lower() and name in x['names'] for x in meta['imports']),'unrecognized import')
    return dict(version=version,reason=reason,steps=steps,reads=reads,writes=writes,length=size,image=image,entry=entry,dll=dll,name=name,module=module,request=request,loads=loads,found=found,released=released,sha256=sha(blob))
def verify(d,log,blob,invalid=False):
    healthy(log)
    need(d['iso']==base['iso']==pin['iso']=='094d2827d9e2c3f53cf40e832f94bcda8201a1a128ca66b000d889f9e82e5928','media')
    need(d['build']==base['build']==pin['build']=='1882a2ed05b8f27211d8ab9bdc65c82e','build')
    need(pin['commit']=='e54a5e430a047311fd659231b88c86632b0bee1c','source')
    need(d['proof']['source_sha256']==d['proof']['clone_sha256']==base['disk'],'clone')
    need(sig['status']=='Valid' and sig['certificate']==vendor['certificate'] and sig['signer']==vendor['signer'],'publisher')
    need(sig['sha512']==vendor['line'].split()[0] and sig['sha256']==vendor['sha256']==meta['msi']=='6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681','input digest')
    need(meta['machine']==332 and meta['magic']==267 and meta['stream']=='Binary.WrappedExe' and meta['sha256']=='a33f62ee551ff8308edee0eb4078a14e3190d6da230c735317b1f390662c1816','PE32 helper')
    worker=read("worker.json")
    need(worker['sha256']==case['files']['reader.exe']=='0d6a5afb2212f1797ba3403f284d154feae560642c3fc0efcd9cda1b16823c25' and worker['bytes']==137216,'worker hash')
    need(pin["checkoutHead"]=="6ef41b0eff6980ba8ea41b43057c280756677bf8",'checkout provenance')
    need(case['arch']=='x64;1033' and list(case['files'])==['reader.exe'],'x64 worker')
    before=d['before']
    need(set(before['files'])==set(base['files'])|{package,inputpath},'clean inputs')
    need(not any(x.lower().startswith('/applications/windows/') for x in before['files']),'preexisting Windows products')
    need('M7_DESKTOP_READY build='+pin['build'] in log,'desktop')
    need(log.count('M8_JOB_FAILED')==1 and log.count('M8_JOB_DONE')==2,'jobs')
    end=0
    code=13 if invalid else 50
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
        present(disk,inputpath,sha(bytes(4096)) if invalid else meta['msi'])
        present(disk,package,case['sha256'])
        need(disk['hashes'][inputpath]['size']==(4096 if invalid else sig['bytes']),'length of input')
        need(not any(p.startswith('/Applications/Windows/') and p!=root[:-1] and not p.startswith(root) for p in disk['files']),'unexpected installed application')
    absent(before,report)
    for disk in (d['install-reader']['disk'],d['run']['disk'],d['boot1-end']):
        present(disk,root+'reader.exe',case['files']['reader.exe'])
        present(disk,root+'.EngacerMSI/source.msi',case['sha256'])
    for disk in (d['run']['disk'],d['boot1-end']):
        if invalid:absent(disk,report)
        else:
            present(disk,report,sha(blob))
            need(disk['hashes'][report]['hex']==blob.hex(),'raw bytes')
    need(not invalid or not blob,'no report for invalid input')
    return dict(pid=int(task[1],16),code=code,report=None if invalid else decode(blob))
def load(name):
    d=read(name+'/observation.json');log=text(name+'/boot1.log')
    f=w/name/'report.bin'
    return d,log,f.read_bytes() if f.exists() else b''
if __name__=='__main__':
    healthy(text('base/install.log'))
    need('M6_INSTALL_PASS' in text('base/install.log'),'installation')
    obs={k:load(k) for k in ('valid','invalid','repeat')}
    results={k:verify(*v,invalid=k=='invalid') for k,v in obs.items()}
    need(obs['valid'][2]==obs['repeat'][2],'repeatability')
    print(json.dumps(dict(media=pin,results=results,io1117=0),indent=2))
    changes=0
    for i in range(len(obs['valid'][2])//4):
        altered=bytearray(obs['valid'][2]);altered[i*4]^=1
        try:verify(*obs['valid'][:2],altered)
        except ValueError:changes+=1
        else:raise RuntimeError('accepted changed word '+str(i))
    for label,mutate in [
        ('ISO',lambda a,b:a.update(iso='0'*64)),
        ('input substitution',lambda a,b:a['before']['hashes'][inputpath].update(sha256='0'*64)),
        ('worker substitution',lambda a,b:a['run']['disk']['hashes'][root+'reader.exe'].update(sha256='0'*64)),
        ('prior result',lambda a,b:a['before']['files'].append(report)),
        ('storage error',lambda a,b:b.append('ERROR_IO_DEVICE 1117')),
        ('extra product',lambda a,b:a['boot1-end']['files'].append('/Applications/Windows/Other/product.bin'))]:
        d,log,blob=copy.deepcopy(obs['valid'])
        extra=[];mutate(d,extra)
        try:verify(d,log+'\n'+'\n'.join(extra),blob)
        except ValueError:changes+=1
        else:raise RuntimeError(label)
    for k in ('valid','invalid'):
        d,log,blob=obs[k]
        fake=log.replace('M8_JOB_FAILED','M8_JOB_DONE')
        try:verify(d,fake,blob,k=='invalid')
        except ValueError:changes+=1
        else:raise RuntimeError('false success '+k)
    d,log,blob=obs['invalid']
    try:verify(d,log,obs['valid'][2],True)
    except ValueError:changes+=1
    else:raise RuntimeError('invalid report')
    print('Rejected',changes,'alterations, including one modified DWORD per report field position and storage error 1117.')


