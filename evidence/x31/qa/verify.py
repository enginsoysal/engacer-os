"""Verify independent X31 observations, including disk bytes, process identities and failure controls."""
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
from fixtures import root as identity
user='/Users/Owner'
result=docs+'result.bin'
def plain(b):return b.split(b'\0',1)[0].decode('ascii')
def raw(disk,path):
    item=disk['hashes'][path]
    b=bytes.fromhex(item['hex'])
    present(disk,path,sha(b))
    need(item['size']==len(b),'size '+path)
    return b
def header(disk,name,stage):
    app=fixture[name]
    b=raw(disk,root(name)+('.Engacer/Standalone.bin' if stage else 'product.bin'))
    need(len(b)==1024 and struct.unpack_from('<QII',b)==(0x314e58544d474e45,1,1024),'product header')
    need(sha(b[:72]+bytes(32)+b[104:])==b[72:104].hex(),'header checksum')
    need(b[40:72].hex()==app['sha256'] and plain(b[104:144])==app['product'] and plain(b[144:400])==user,'product identity')
    gen=struct.unpack_from('<Q',b,920)[0]
    need(gen>0,'generation')
    owner=sha(user.encode()+b'\0'+app['product'].encode()+b'\0'+b[920:928])
    key=sha(owner.encode()+b[40:72])[:32]
    return root(name)+'.Engacer/Setup/'+key+('.pending' if stage else ''),gen,sha(b)
def answer(b,name,stage):
    bits,pid,phase,value,output=struct.unpack('<III16s16s',b)
    need(bits==64 and pid!=0 and phase==stage,'child mode')
    need(value.hex()==fixture[name]['value'],'challenge')
    need(output==bytes(t^((13*i+stage+pid)&255) for i,t in enumerate(value[::-1])),'response')
    return pid,output.hex()
def payload(disk,name,stage=True):
    path,gen,header_hash=header(disk,name,stage)
    app=fixture[name]
    directory=path+'/Drive/'
    b=raw(disk,directory+'Demo.exe')
    need(b==(w/'inputs/Demo.exe').read_bytes() and sha(b)==app['demo'],'PE64 bytes')
    child,reply=answer(raw(disk,directory+'response.bin'),name,1)
    bits,pid,created,error,handles,cpid,tid,wait,got,code,closed=struct.unpack('<11I',raw(disk,directory+'parent.bin'))
    need(bits==32 and pid and tid and child==cpid!=pid,'process')
    need((created,error,handles,wait,got,code,closed)==(1,0,3,0,1,0,3),'child status')
    prefix=path+'/Registry/'+sha(user.encode())[:32]+'/'
    keys=set()
    values=[]
    for p in disk['hashes']:
        if not p.startswith(prefix):continue
        b=raw(disk,p)
        if len(b)==1808:
            m,t,u,k,display=struct.unpack('<QQ256s768s768s',b)
            need(m==0x314b52454734314d and plain(u)==user and plain(k)==plain(display).lower(),'key')
            keys.add(plain(k))
        else:
            m,kind,size,u,k,n,display=struct.unpack_from('<QII256s768s256s256s',b)
            need(m==0x315652454734314d and kind==3 and size==16,'value type')
            need((plain(u),plain(k),plain(n),plain(display))==(user,'software\\field','data','Data'),'HKCU')
            values.append(b[1552:].hex())
    need(keys=={'software','software\\field'} and values==[app['value']],'private registry')
    h=hashlib.sha256()
    drive=0
    count=[0,0]
    for p in disk['order']:
        if not p.startswith((path+'/Drive',path+'/Registry')):continue
        item=disk['hashes'].get(p)
        h.update(p[len(path):].encode()+b'\0'+struct.pack('<IQ',1 if item else 2,item['size'] if item else 0))
        if item:
            h.update(bytes.fromhex(item['sha256']))
            count[int('/Registry/' in p)]+=1
            if '/Drive/' in p:drive+=item['size']
    need(count==[3,3],'staged contents')
    return dict(path=path.removesuffix('.pending'),generation=gen,header=header_hash,stage=h.hexdigest(),drive=drive,pid=pid,child=child,code=code,output=reply,value=values[0])
def receipt(disk,info):
    path=info['path']
    b=raw(disk,path+'/review.bin')
    magic,gen,n,src,stage,drive,reg=struct.unpack('<QQQ32s32sII',b)
    need((magic,gen,n,drive,reg)==(0x3150525554455345,info['generation'],info['drive'],3,3),'receipt counts')
    need(stage.hex()==info['stage'] and src.hex()==fixture['a']['sha256'],'receipt digests')
    need(raw(disk,path+'/source.exe')==(w/'inputs/a.exe').read_bytes(),'installer cached bytes')
    absent(disk,path+'.pending')
    absent(disk,root('a')+'.Engacer/Standalone.bin')
def ordered(segment,events):
    pos=0
    for line in events:
        idx=segment.find(line,pos)
        need(idx>=pos,'missing or unordered '+line)
        pos=idx+len(line)

def verify(d,logs,output):
    need(d['iso']==base['iso']==pin['iso'] and d['build']==base['build']==pin['build'],'media')
    need(d['proof']['source_sha256']==d['proof']['clone_sha256']==base['disk'],'clone')
    for log in logs:healthy(log)
    need('M6_INSTALL_PASS' in logs[0],'installation')
    for i,log in enumerate(logs[1:],1):
        need('M7_DESKTOP_READY build='+pin['build'] in log,'desktop')
        need(log.count('M8_JOB_FAILED')==int(i==1) and log.count('M8_JOB_DONE')==[0,3,1,0][i],'jobs')
        need(log.count('M142_CHILD_CREATED')==log.count('M142_CHILD_EXIT')==2*int(i==1),'children')
    fnv=2166136261
    for byte in (w/'inputs/Demo.exe').read_bytes():fnv=((fnv^byte)*16777619)&0xffffffff
    event='source-fnv32='+str(fnv)+'\nPE source path: '
    info={}
    end=0
    before=d['before']
    for name in ('a','b'):
        app=fixture[name]
        r=root(name)[:-1]
        setup=(w/'inputs'/(name+'.exe')).read_bytes()
        need(identity(setup)==app['product'] and sha(setup)==app['sha256'],'source identity')
        source=user+'/Downloads/'+name+'.exe'
        present(before,source,app['sha256'])
        for disk in (before,d['boot1-begin'],d['review-'+name]['disk']):
            absent(disk,r)
        review=d['review-'+name]
        job=d['install-'+name]
        need(review['boot']==job['boot']==1 and end<=review['start']<review['end']<=job['start']<job['staged']<=job['end']<=len(logs[1]),'interval')
        end=job['end']
        need('M8_JOB_DONE code='+num(0) in logs[1][review['start']:review['end']],'review')
        pending=job['pending']
        data=payload(pending,name)
        info[name]=data
        need(event+data['path']+'.pending/Drive/Demo.exe' in job['worker'].replace('\r',''),'staged mapping')
        absent(pending,r+'/product.bin')
        absent(pending,data['path'])
        absent(pending,result)
        pid=num(data['pid'])
        child=num(data['child'])
        segment=logs[1][job['start']:job['staged']]
        ordered(segment,[
            'PE32_APP path='+source+' pid='+pid,
            'M8_CPL3_CREATED command='+num(3)+' pid='+pid,
            'M142_CHILD_CREATED command='+num(3)+' pid='+child,
            'W8_PROCESS_CREATE parent='+pid+' child='+child+' machine=amd64',
            'M142_CHILD_EXIT pid='+child+' code='+num(0)])
        need('M8_JOB_' not in segment and 'M142_ROOT_EXIT' not in segment,'stage reached')
        terminal=logs[1][job['staged']:end]
        if name=='a':
            ordered(terminal,['M142_ROOT_EXIT pid='+pid+' code='+num(0),'M8_JOB_DONE code='+num(0)])
        else:
            ordered(terminal,['M142_ROOT_EXIT pid='+pid+' code='+num(1223),'M8_JOB_FAILED code='+num(1223)])
    need(info['a']['path']!=info['b']['path'] and info['a']['value']!=info['b']['value'],'distinct setups')
    launch=d['launch']
    for disk in (d['install-a']['disk'],d['review-b']['disk'],d['install-b']['pending'],d['install-b']['disk'],
                 d['boot1-end'],d['boot2-begin'],launch['disk'],d['boot2-end'],d['boot3-begin'],d['boot3-end']):
        need(payload(disk,'a',False)==info['a'],'changed on publication')
        receipt(disk,info['a'])
        if disk is not d['install-b']['pending']:absent(disk,root('b')[:-1])
    for disk in (before,d['boot1-end'],d['boot2-begin']):absent(disk,result)
    for disk in (launch['disk'],d['boot2-end'],d['boot3-begin'],d['boot3-end']):
        need(raw(disk,result)==output,'persistent output')
    pid,reply=answer(output,'a',0)
    need(launch['boot']==2 and 0<=launch['start']<launch['end']<=len(logs[2]),'cold interval')
    ordered(logs[2][launch['start']:launch['end']],[
        'M8_CPL3_CREATED command='+num(3)+' pid='+num(pid),
        'W8_TASK pid='+num(pid)+' owner='+fixture['a']['product']+' generation='+num(info['a']['generation']),
        'M142_ROOT_EXIT pid='+num(pid)+' code='+num(0),'M8_JOB_DONE code='+num(0)])
    need(event+info['a']['path']+'/Drive/Demo.exe' in launch['worker'].replace('\r','') and 'Output '+reply in launch['worker'],'cold output')
    return {**info,'launch':dict(pid=pid,output=reply,sha256=sha(output))}

if __name__=='__main__':
    d=read('trial/observation.json')
    logs=[text('base/install.log')]+[text('trial/boot%d.log'%i) for i in (1,2,3)]
    result_bytes=(w/'trial/result.bin').read_bytes()
    print(json.dumps(verify(d,logs,result_bytes),indent=2))
    changes=[]
    def reject(label,d=d,logs=logs):
        try:verify(d,logs,result_bytes)
        except ValueError as e:changes.append((label,str(e)));return
        raise RuntimeError('accepted '+label)
    def mutate(name,key,suffix,offset):
        fake=copy.deepcopy(d)
        disk=fake['install-'+name][key]
        item,=[v for p,v in disk['hashes'].items() if p.startswith(root(name)) and p.endswith(suffix)]
        b=bytearray.fromhex(item['hex'])
        b[offset]^=1
        item.update(hex=b.hex(),sha256=sha(b))
        reject(name+' '+suffix+' '+str(offset),d=fake)
    for name in ('a','b'):
        for suffix,offset in [('Standalone.bin',920),('parent.bin',20),('parent.bin',36),('response.bin',12),('response.bin',28),('Demo.exe',24)]:
            mutate(name,'pending',suffix,offset)
    for suffix,offset in [('review.bin',8),('review.bin',56),('source.exe',32),('product.bin',104)]:
        mutate('a','disk',suffix,offset)
    reject('1117',logs=[*logs[:-1],logs[-1]+'\nERROR 1117\n'])
    reject('serial process',logs=[logs[0],logs[1].replace('M142_CHILD_EXIT','dropped'),*logs[2:]])
    reject('cancel status',logs=[logs[0],logs[1].replace(num(1223),num(0)),*logs[2:]])
    altered=copy.deepcopy(d)
    altered['boot3-end']['files'].append(root('b')+'product.bin')
    reject('returned canceled product',d=altered)
    altered=copy.deepcopy(d)
    altered['boot3-end']['hashes'][result]['sha256']='changed'
    reject('cold-boot persistence',d=altered)
    reject('ISO',d={**d,'iso':'invalid'})
    print('Rejected',len(changes),'changes')
    for label,reason in changes:print(label,reason)

