"""Verify independent X29 observations, including disk bytes, process identities and failure controls."""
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
def leaf(name):return 'meter.dll' if name=='a' else 'remote.dll'
def other(name):return 'a' if name=='b' else 'b'
def view(bits):return 'System/'+('SysWOW64' if bits=='32' else 'System32')+'/'
def installed(disk,name):
    app=fixture[name];path=root(name)
    expect={'reader32.exe','reader64.exe'}|{view(bits)+leaf(name) for bits in ('32','64')}
    need(set(app['files'])==expect and app['arch']=='x64;1033','fixtures')
    for f,digest in app['files'].items():present(disk,path+f,digest)
    present(disk,path+'.EngacerMSI/source.msi',app['sha256'])
    need(path+'product.bin' in disk['files'],'registration')
    for bits in ('32','64'):
        absent(disk,path+view(bits)+leaf(other(name)))
def shared(disk,data):
    path=docs+'shared.dat'
    present(disk,path,sha(data))
    need(disk['hashes'][path]['hex']==data.hex(),'shared bytes')
def decode(tag,record,opened,data):
    name,bits=tag[0],tag[1:]
    app=fixture[name]
    need(len(record)==104 and len(data)==4,'width')
    r=struct.unpack('<26I',record)
    need(r[0]==int(bits) and r[1],'process')
    x=struct.unpack('<I',data)[0]
    need(r[2]==x,'shared input')
    need(r[3]==len(opened) and sha(opened)==app['files'][view(bits)+leaf(name)],'selected file')
    start=struct.unpack_from('<I',opened,60)[0]
    need(opened[start:start+4]==b'PE\0\0' and opened[start+23]&32 and
         struct.unpack_from('<H',opened,start+4)[0]==(0x14c if bits=='32' else 0x8664),'DLL architecture')
    salt=app['salts'][int(bits=='32')]
    value=((x*2654435761+1)&0xffffffff)^salt
    need(r[4:9]==(1,0,1,value,1),'absolute result')
    need(r[9:14]==(1,0,1,value,1),'bare result')
    need(r[14:19]==(0,126,0,0,0) and r[19:24]==(0,126,0,0,0),'remote library')
    need(r[24:]==(0,2),'remote read')
    return dict(bits=r[0],pid=r[1],input=x,absolute=value,bare=r[12],errors=[r[15],r[20],r[25]],
                requested='C:\\Windows\\System32\\'+leaf(name),path=root(name)+view(bits)+leaf(name),sha256=sha(opened))
def verify(d,logs,raw):
    need(d['iso']==base['iso']==pin['iso'] and d['build']==base['build']==pin['build'],'media')
    need(d['proof']['source_sha256']==d['proof']['clone_sha256']==base['disk'],'clone')
    healthy(logs[0])
    need('M6_INSTALL_PASS' in logs[0],'installation')
    before=d['before']
    data=(w/'seed.bin').read_bytes()
    shared(before,data)
    for name in ('a','b'):
        absent(before,root(name)[:-1])
        present(before,'/Users/Owner/Downloads/'+name+'.msi',fixture[name]['sha256'])
        absent(d['review-'+name]['disk'],root(name)[:-1])
    seen={}
    observed={}
    apps=[]
    for boot,jobs in enumerate((['review-a','install-a','review-b','install-b','a64','a32'],['b32','b64'],[]),1):
        log=logs[boot]
        healthy(log)
        need('M7_DESKTOP_READY build='+pin['build'] in log,'desktop')
        need('M8_JOB_FAILED' not in log and log.count('M8_JOB_DONE')==len(jobs),'job count')
        tag='boot'+str(boot)
        def unchanged(disk):
            for app in apps:installed(disk,app)
            for path,b in seen.items():present(disk,path,sha(b))
        first=d[tag+'-begin']
        unchanged(first)
        shared(first,data)
        end=0
        for key in jobs:
            row=d[key]
            disk=row['disk']
            need(row['boot']==boot and end<=row['start']<row['end']<=len(log),'interval')
            end=row['end']
            segment=log[row['start']:end]
            need(segment.count('M8_JOB_DONE code='+num(0))==1 and segment.count('M8_CPL3_CREATED')==1,'job')
            if key.startswith('install-'):apps.append(key[-1])
            unchanged(disk)
            if '-' in key:
                shared(disk,data)
                continue
            name,bits=key[0],key[1:]
            need(len(apps)==2,'both installed')
            for prefix in ('record','opened'):
                path=docs+prefix+key+'.bin'
                absent(before,path)
                absent(first,path)
                absent(d['install-b']['disk'],path)
                seen[path]=raw[prefix+key]
                need(disk['hashes'][path]['hex']==seen[path].hex(),'disk bytes')
            unchanged(disk)
            info=decode(key,raw['record'+key],raw['opened'+key],data)
            observed[key]=info
            data=struct.pack('<I',info['absolute'])
            shared(disk,data)
            pid=num(info['pid'])
            order=['M8_CPL3_CREATED command='+num(3)+' pid='+pid,
                   'W8_TASK pid='+pid+' owner='+fixture[name]['product']+' generation=',
                   'M142_ROOT_EXIT pid='+pid+' code='+num(0),'M8_JOB_DONE code='+num(0)]
            pos=0
            for event in order:
                idx=segment.find(event,pos)
                need(idx>=pos,'missing or unordered '+event)
                pos=idx+len(event)
            if bits=='32':
                need(segment.count('PE32_DLL_MAP path='+info['path']+' base=')==2 and
                     segment.count('PE32_DLL_UNMAP base=')==2,'mapping')
            else:
                fnv=2166136261
                for b in raw['opened'+key]:fnv=((fnv^b)*16777619)&0xffffffff
                line64='source-fnv32='+str(fnv)+'\nPE source path: '+info['path']+'\n'
                need(row['worker'].replace('\r','').count(line64)==2,'64-bit mapping and checksum')
            line='Input=%08x result=%08x bare=%08x missing=0000007e'%(info['input'],info['absolute'],info['bare'])
            need(line in row['worker'],'console')
        unchanged(d[tag+'-end'])
        shared(d[tag+'-end'],data)
    need(len(set(t['sha256'] for t in observed.values()))==4 and len(set(t['absolute'] for t in observed.values()))==4,'distinct results')
    return observed
if __name__=='__main__':
    d=read('trial/observation.json')
    logs=[text('base/install.log')]+[text('trial/boot%d.log'%i) for i in (1,2,3)]
    raw={x.stem:x.read_bytes() for x in (w/'trial').glob('*.bin')}
    print(json.dumps(verify(d,logs,raw),indent=2))
    changes=[]
    def reject(label,d=d,logs=logs,raw=raw):
        try:verify(d,logs,raw)
        except ValueError as e:changes.append((label,str(e)));return
        raise RuntimeError('accepted '+label)
    for tag in ('a64','a32','b32','b64'):
        for offset,label in [(28,'absolute'),(48,'leaf'),(60,'foreign'),(96,'file')]:
            key='record'+tag
            altered=bytearray(raw[key]);altered[offset]^=1
            fake=copy.deepcopy(d)
            row=fake[tag]['disk']['hashes'][docs+key+'.bin']
            row.update(sha256=sha(altered),hex=altered.hex())
            reject(key+' '+label,d=fake,raw={**raw,key:bytes(altered)})
    reject('1117',logs=[*logs[:-1],logs[-1]+'\nERROR 1117\n'])
    reject('serial process',logs=[logs[0],logs[1].replace('PE32_DLL_MAP','DROP_DLL_MAP'),*logs[2:]])
    altered=copy.deepcopy(d)
    altered['boot3-end']['hashes'].pop(docs+'shared.dat')
    reject('cold-boot persistence',d=altered)
    reject('ISO',d={**d,'iso':'invalid'})
    print('Rejected',len(changes),'changes')
    for label,reason in changes:print(label,reason)

