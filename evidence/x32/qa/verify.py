"""Verify independent X32 observations, including disk bytes, process identities and failure controls."""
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
    expect={'reader32.exe','reader64.exe'}|{view(bits)+f for bits in ('32','64') for f in (leaf(name),'sample.dll')}
    need(set(app['files'])==expect and app['arch']=='x64;1033','fixtures')
    for f,digest in app['files'].items():present(disk,path+f,digest)
    present(disk,path+'.EngacerMSI/source.msi',app['sha256'])
    need(path+'product.bin' in disk['files'],'registration')
    for bits in ('32','64'):absent(disk,path+view(bits)+leaf(other(name)))
def plain(b):return b.split(b'\0',1)[0].decode('ascii')
def raw(disk,path):
    b=bytes.fromhex(disk['hashes'][path]['hex'])
    present(disk,path,sha(b))
    need(len(b)==disk['hashes'][path]['size'],'length')
    return b
def measure(x,salt):return ((x*2654435761+1)&0xffffffff)^salt
def challenge(tag):
    return struct.unpack_from('<I',(w/'seed.bin').read_bytes(),4*('a32','b64','a64','b32').index(tag))[0]
def values(tag):
    app=fixture[tag[0]]
    seed=challenge(tag)
    first=measure(seed,app['salts'][int(tag[1:]=='32')])
    return seed,first,first^0x7355a94a
def inspect(disk,tag):
    name=tag[0]
    own=leaf(name)[:-4]
    seed,first,v=values(tag)
    home=root(name)+'.Engacer/'
    principal=sha(b'/Users/Owner')[:32]+'/'
    temp=home+'Temp/'+principal
    for f,value in [('common',v),(own,first)]:
        path=temp+f+'.dat'
        need(raw(disk,path)==struct.pack('<I',value),'private temp')
    absent(disk,temp+leaf(other(name))[:-4]+'.dat')
    reg=home+'Registry/'+principal
    keys=set()
    found={}
    for p in disk['hashes']:
        if not p.startswith(reg):continue
        blob=raw(disk,p)
        if len(blob)==1808:
            m,t,u,k,display=struct.unpack('<QQ256s768s768s',blob)
            need(m==0x314b52454734314d and plain(u)=='/Users/Owner' and plain(k)==plain(display).lower(),'key')
            keys.add(plain(k))
        else:
            m,kind,size,u,k,n,display=struct.unpack_from('<QII256s768s256s256s',blob)
            need(m==0x315652454734314d and kind==4 and size==4 and len(blob)==1556,'value type')
            need((plain(u),plain(k),plain(n))==('/Users/Owner','software\\field',plain(display).lower()),'private HKCU')
            need(plain(n) not in found,'duplicate')
            found[plain(n)]=struct.unpack('<I',blob[1552:])[0]
    need(keys=={'software','software\\field'} and found=={'data':seed,own:v},'private data')
    return temp+'common.dat',reg
def decode(tag,record,opened,ready,peer,disk):
    name,bits=tag[0],tag[1:]
    app=fixture[name]
    need(len(record)==336 and len(ready)==len(peer)==8,'length')
    r=struct.unpack_from('<20I',record)
    need(r[0]==int(bits) and r[1]!=0,'reader')
    request=record[80:].decode('utf-16le').split('\0')[0]
    need(request=='C:\\Users\\Owner\\AppData\\Temp\\' and r[3:6]==(len(request)+1,len(request),0xbeef),'temp path bounds')
    seed,first,v=values(tag)
    need((r[2],r[8])==(seed,first),'first call')
    need(struct.unpack('<II',ready)==r[9:11]==(r[1],seed^r[1]^first),'send')
    need(struct.unpack('<II',peer)==r[11:13] and r[11]!=r[1],'peer')
    need(r[13:17]==(v,first,seed,v),'read after peer')
    need(r[17:]==(126,2,2),'foreign object')
    k=int(bits=='32')
    need(r[6]==measure(seed^v^r[12],app['salts'][k]),'common dll')
    need(r[7]==measure(v^first^r[11],app['salts'][k+2]),'unique dll')
    dll=view(bits)+'sample.dll'
    need(sha(opened)==app['files'][dll],'opened dll')
    temp,reg=inspect(disk,tag)
    return dict(bits=r[0],pid=r[1],peer=r[11],input=seed,ready=r[10],received=r[12],results=list(r[6:9]),
                path=root(name)+dll,sha256=sha(opened),temp=temp,virtual=request,registry=reg,
                tempValue=r[13],registryValue=r[15],foreign=list(r[17:]))
def verify(d,logs,blobs):
    need(d['iso']==base['iso']==pin['iso'] and d['build']==base['build']==pin['build'],'media')
    need(d['proof']['source_sha256']==d['proof']['clone_sha256']==base['disk'],'clone')
    for log in logs:healthy(log)
    need('M6_INSTALL_PASS' in logs[0],'installation')
    for log in logs[1:]:
        need('M7_DESKTOP_READY build='+pin['build'] in log,'desktop')
        need('M8_JOB_FAILED' not in log,'jobs')
    before=d['before']
    tags=('a32','b64','a64','b32')
    need(len(set(challenge(t) for t in tags))==4,'distinct seeds')
    need(len(set(v for a in fixture.values() for f,v in a['files'].items() if f.endswith('.dll')))==8,'distinct modules')
    for tag in tags:
        present(before,docs+'seed'+tag+'.bin',sha(struct.pack('<I',challenge(tag))))
        for f in ('ready','record','opened'):absent(before,docs+f+tag+'.bin')
    for name in ('a','b'):
        absent(before,root(name)[:-1])
        present(before,'/Users/Owner/Downloads/'+name+'.msi',fixture[name]['sha256'])
        absent(d['review-'+name]['disk'],root(name)[:-1])
        installed(d['install-'+name]['disk'],name)
    end=0
    for key in ('review-a','install-a','review-b','install-b'):
        row=d[key]
        need(row['boot']==1 and end<=row['start']<row['end']<=len(logs[1]),'install interval')
        end=row['end']
        segment=logs[1][row['start']:end]
        need(segment.count('M8_JOB_DONE code='+num(0))==1 and segment.count('M8_CPL3_CREATED')==1,'job')
    observed={}
    for boot,(left,right) in enumerate((('a32','b64'),('a64','b32')),2):
        log=logs[boot]
        row=d[left+'-'+right]
        need(row['boot']==boot and row['start']<row['second']<row['end']<=len(log),'pair interval')
        first=d['boot%d-begin'%boot]
        middle=row['middle']
        last=row['disk']
        for point in (first,middle,last,d['boot%d-end'%boot]):
            for name in ('a','b'):installed(point,name)
        for tag in (left,right):
            for f in ('record','opened','ready'):
                path=docs+f+tag+'.bin'
                absent(first,path)
                if f=='record' or tag==right:absent(middle,path)
                else:need(raw(middle,path)==blobs[f+tag],'early bytes')
                need(raw(last,path)==blobs[f+tag],'published bytes')
        inspect(middle,left)
        for tag,peer in ((left,right),(right,left)):
            info=decode(tag,blobs['record'+tag],blobs['opened'+tag],blobs['ready'+tag],blobs['ready'+peer],last)
            observed[tag]=info
            pid=num(info['pid'])
            segment=log[row['start']:row['second']] if tag==left else log[row['second']:row['end']]
            need('W8_TASK pid='+pid+' owner='+fixture[tag[0]]['product']+' generation=' in segment,'task identity')
            if info['bits']==32:
                need('PE32_APP path='+root(tag[0])+'reader32.exe pid='+pid in segment,'x86 source')
                need('PE32_DLL_MAP path='+info['path']+' base=' in segment,'x86 mapping')
        segment=log[row['start']:row['end']]
        opened=segment.index('W8_TASK pid='+num(observed[right]['pid']))
        for tag,kind in ((left,'M142_ROOT_EXIT'),(right,'M142_CHILD_EXIT')):
            event=kind+' pid='+num(observed[tag]['pid'])+' code='+num(0)
            need(segment.find(event)>opened,'overlap')
        need('W8_TASK_EXIT pid=' in segment and 'M8_JOB_DONE code='+num(0) in segment,'terminal')
    for point in (d['boot4-begin'],d['boot4-end']):
        for name in ('a','b'):installed(point,name)
        for tag in ('a64','b32'):inspect(point,tag)
        for f,b in blobs.items():need(raw(point,docs+f+'.bin')==b,'persistent bytes')
    return observed

if __name__=='__main__':
    d=read('trial/observation.json')
    logs=[text('base/install.log')]+[text('trial/boot%d.log'%i) for i in (1,2,3,4)]
    blobs={x.stem:x.read_bytes() for x in (w/'trial').glob('*.bin')}
    print(json.dumps(verify(d,logs,blobs),indent=2))
    changes=[]
    def reject(label,d=d,logs=logs,blobs=blobs):
        try:verify(d,logs,blobs)
        except ValueError as e:changes.append((label,str(e)));return
        raise RuntimeError('accepted '+label)
    for tag in ('a32','b64','a64','b32'):
        for index,label in [(3,'required'),(6,'common DLL'),(7,'private DLL'),(12,'handshake'),(13,'temp'),(15,'registry'),(17,'foreign DLL'),(18,'foreign temp'),(19,'foreign registry')]:
            key='record'+tag
            altered=bytearray(blobs[key]);altered[4*index]^=1
            fake=copy.deepcopy(d)
            pair='a32-b64' if tag in ('a32','b64') else 'a64-b32'
            row=fake[pair]['disk']['hashes'][docs+key+'.bin']
            row.update(sha256=sha(altered),hex=altered.hex())
            reject(key+' '+label,d=fake,blobs={**blobs,key:bytes(altered)})
    reject('1117',logs=[*logs[:-1],logs[-1]+'\nERROR 1117\n'])
    reject('overlap',logs=[*logs[:2],logs[2].replace('M142_ROOT_EXIT','M142_VOID_EXIT'),*logs[3:]])
    altered=copy.deepcopy(d)
    altered['boot4-end']['hashes'][docs+'recordb32.bin']['sha256']='changed'
    reject('cold-boot persistence',d=altered)
    reject('ISO',d={**d,'iso':'invalid'})
    print('Rejected',len(changes),'changes')
    for label,reason in changes:print(label,reason)


