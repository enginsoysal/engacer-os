"""Verify independent X30 observations, including disk bytes, process identities and failure controls."""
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
def installed(disk,name,registry,raw):
    app=fixture[name];path=root(name)
    need(set(app['files'])=={'reader32.exe','reader64.exe'} and app['arch']=='x64;1033','fixtures')
    for f,digest in app['files'].items():present(disk,path+f,digest)
    present(disk,path+'.EngacerMSI/source.msi',app['sha256'])
    need(path+'product.bin' in disk['files'],'registration')
    prefix=path+'.Engacer/Registry/'
    selected={p:f for p,f in registry.items() if p.startswith(prefix)}
    need(set(selected)=={p for p in disk['hashes'] if p.startswith(prefix)},'unexpected registry entries')
    for p,f in selected.items():
        present(disk,p,sha(raw[f[:-4]]))
def plain(b):return b.split(b'\0',1)[0].decode('ascii')
def inspect(registry,raw):
    result={}
    need(len(registry)==len(set(registry.values()))==16,'registry record count')
    for name in ('a','b'):
        app=fixture[name]
        key=app['key'].lower()
        field=app['valueName'].lower()
        for bits in ('32','64'):
            user='/Machine/'+bits
            prefix=root(name)+'.Engacer/Registry/'+sha(user.encode())[:32]+'/'
            count=0
            keys=set()
            for p,f in registry.items():
                if not p.startswith(prefix):continue
                blob=raw[f[:-4]]
                if len(blob)==1808:
                    m,t,u,k,display=struct.unpack('<QQ256s768s768s',blob)
                    need(m==0x314b52454734314d and plain(u)==user and plain(k)==plain(display).lower(),'key')
                    target=prefix+'k'+sha(plain(k).encode())[:32]
                    need(p in (target,target+'/$key'),'key path')
                    keys.add(plain(k))
                else:
                    m,kind,size,u,k,n,display=struct.unpack_from('<QII256s768s256s256s',blob)
                    need(m==0x315652454734314d and kind==3 and size==16,'value type')
                    need((plain(u),plain(k),plain(n),plain(display))==(user,key,field,app['valueName']),'value path')
                    need(blob[1552:].hex()==app['values'][bits],'persisted value')
                    target=prefix+'k'+sha(key.encode())[:32]
                    h=sha(field.encode())
                    need(p in (target+'.'+h[:29],target+'/v'+h[:32]),'value path hash')
                    result[name+bits]=dict(path=p,name=plain(display),value=blob[1552:].hex(),sha256=sha(blob))
                    count+=1
            need(count==1 and keys=={'software','software\\field',key},'view contents')
    need(len(set(t['value'] for t in result.values()))==4,'distinct data')
    return result
def decode(tag,record):
    name,bits=tag[0],tag[1:]
    app=fixture[name]
    need(len(record)==564,'width')
    r=struct.unpack_from('<8I',record)
    need(r[0]==int(bits) and r[1],'process')
    need(r[2:4]==(87,0),'invalid combination')
    need(r[4:]==(5,5,5,5),'write/create')
    values=[[],[]]
    own=int(name=='b')
    views=[bits,'32','64','32','64','64','32']
    for i,view in enumerate(views):
        pos=32+i*76
        need(struct.unpack_from('<5I',record,pos)==(0,0,5,0,0),'parent/child, write and close')
        for side in range(2):
            ret,kind,size,value=struct.unpack_from('<III16s',record,pos+20+side*28)
            if side==own:need((ret,kind,size,value.hex())==(0,3,16,app['values'][view]),'chosen view')
            else:need(ret==2 and value==bytes(16),'foreign value')
            values[side].append(value.hex())
    line='Target '+' '.join(x[:2] for x in values[0])+' Control '+' '.join(x[:2] for x in values[1])
    return dict(bits=r[0],pid=r[1],views=views,reported=values[own],console=line,foreign=2,invalid=r[2],permissions=r[4:])

def verify(d,logs,raw):
    need(d['iso']==base['iso']==pin['iso'] and d['build']==base['build']==pin['build'],'media')
    need(d['proof']['source_sha256']==d['proof']['clone_sha256']==base['disk'],'clone')
    healthy(logs[0])
    need('M6_INSTALL_PASS' in logs[0],'installation')
    before=d['before']
    registry=d['registry']
    storage=inspect(registry,raw)
    for name in ('a','b'):
        absent(before,root(name)[:-1])
        present(before,'/Users/Owner/Downloads/'+name+'.msi',fixture[name]['sha256'])
        absent(d['review-'+name]['disk'],root(name)[:-1])
    seen={}
    observed={}
    apps=[]
    for boot,jobs in enumerate((['review-a','install-a','review-b','install-b'],['a64','a32'],['b32','b64'],[]),1):
        log=logs[boot]
        healthy(log)
        need('M7_DESKTOP_READY build='+pin['build'] in log,'desktop')
        need('M8_JOB_FAILED' not in log and log.count('M8_JOB_DONE')==len(jobs),'job count')
        tag='boot'+str(boot)
        def unchanged(disk):
            for app in apps:installed(disk,app,registry,raw)
            for path,b in seen.items():present(disk,path,sha(b))
        first=d[tag+'-begin']
        unchanged(first)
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
                continue
            name,bits=key[0],key[1:]
            need(len(apps)==2,'both installed')
            path=docs+'record'+key+'.bin'
            absent(before,path)
            absent(first,path)
            absent(d['install-b']['disk'],path)
            seen[path]=raw['record'+key]
            need(disk['hashes'][path]['hex']==seen[path].hex(),'disk bytes')
            unchanged(disk)
            info=decode(key,raw['record'+key])
            observed[key]=info
            pid=num(info['pid'])
            order=['M8_CPL3_CREATED command='+num(3)+' pid='+pid,
                   'W8_TASK pid='+pid+' owner='+fixture[name]['product']+' generation=',
                   'M142_ROOT_EXIT pid='+pid+' code='+num(0),'M8_JOB_DONE code='+num(0)]
            pos=0
            for event in order:
                idx=segment.find(event,pos)
                need(idx>=pos,'missing or unordered '+event)
                pos=idx+len(event)
            path=root(name)+'reader'+bits+'.exe'
            if bits=='32':need('PE32_APP path='+path+' pid='+pid in segment,'PE32 launch')
            else:need('PE source path: '+path in row['worker'],'PE64 launch')
            need(info['console'] in row['worker'],'console')
        unchanged(d[tag+'-end'])
    return {**observed,'storage':storage}
if __name__=='__main__':
    d=read('trial/observation.json')
    logs=[text('base/install.log')]+[text('trial/boot%d.log'%i) for i in (1,2,3,4)]
    raw={x.stem:x.read_bytes() for x in (w/'trial').glob('*.bin')}
    print(json.dumps(verify(d,logs,raw),indent=2))
    changes=[]
    def reject(label,d=d,logs=logs,raw=raw):
        try:verify(d,logs,raw)
        except ValueError as e:changes.append((label,str(e)));return
        raise RuntimeError('accepted '+label)
    for tag in ('a64','a32','b32','b64'):
        own=int(tag[0]=='b')
        for offset,label in [(8,'invalid'),(16,'write'),(64+28*own,'default'),(52+28*(1-own),'foreign'),(64+76*5+28*own,'opposite')]:
            key='record'+tag
            altered=bytearray(raw[key]);altered[offset]^=1
            fake=copy.deepcopy(d)
            row=fake[tag]['disk']['hashes'][docs+key+'.bin']
            row.update(sha256=sha(altered),hex=altered.hex())
            reject(key+' '+label,d=fake,raw={**raw,key:bytes(altered)})
    reject('1117',logs=[*logs[:-1],logs[-1]+'\nERROR 1117\n'])
    f=next(k for k in raw if '-reg-' in k and len(raw[k])==1568)
    reject('persisted value',raw={**raw,f:raw[f][:-1]+bytes([raw[f][-1]^1])})
    altered=copy.deepcopy(d)
    altered['boot4-end']['hashes'].pop(docs+'recordb64.bin')
    reject('cold-boot persistence',d=altered)
    reject('ISO',d={**d,'iso':'invalid'})
    print('Rejected',len(changes),'changes')
    for label,reason in changes:print(label,reason)

