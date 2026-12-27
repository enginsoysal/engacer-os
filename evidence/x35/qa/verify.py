"""Verify independent X35 observations, including disk bytes, process identities and failure controls."""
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
def installed(disk,key):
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

        present(disk,prefix+f,digest)
    absent(disk,prefix+'.EngacerMSI/maintenance')
    return gen,sha(b)

def counter(key):return '/Data/Windows/InstallGenerations/'+fixture[key]['product']
def check(disk,key,gen,advanced=False):
    app=fixture[key]
    header=installed(disk,key)
    need(header[0]==gen,'registered generation')
    need(raw(disk,counter(key))==struct.pack('<Q',gen+int(advanced)),'counter')
    need(raw(disk,root(key)+'data.bin').hex()==app['salt'],'file bytes')
    prefix=root(key)+'.Engacer/Registry/'+sha(b'/Machine/64')[:32]+'/'
    keys=set()
    count=0
    for p in disk['hashes']:
        if not p.startswith(prefix):continue
        blob=raw(disk,p)
        if len(blob)==1808:
            m,t,u,k,display=struct.unpack('<QQ256s768s768s',blob)
            need(m==0x314b52454734314d and plain(u)=='/Machine/64' and plain(k)==plain(display).lower(),'key')
            target=prefix+'k'+sha(plain(k).encode())[:32]
            need(p in (target,target+'/$key'),'key path')
            keys.add(plain(k))
        else:
            m,kind,size,u,k,n,display=struct.unpack_from('<QII256s768s256s256s',blob)
            need(m==0x315652454734314d and kind==3 and size==4,'value type')
            need((plain(u),plain(k),plain(n),plain(display))==('/Machine/64','software\\field','value','Value'),'value path')
            need(blob[1552:].hex()==app['value'],'persisted value')
            target=prefix+'k'+sha(plain(k).encode())[:32]
            h=sha(b'value')
            need(p in (target+'.'+h[:29],target+'/v'+h[:32]),'value path hash')
            count+=1
    need(keys=={'software','software\\field'} and count==1,'key set')
    return header
def observed(row,label,key,gen,segment):
    app=fixture[key]
    words=struct.unpack('<II',bytes.fromhex(app['salt']))
    val=int.from_bytes(bytes.fromhex(app['value']),'little')
    def fields(src,mark,n):
        matches=re.findall(r'(?m)^'+mark+r' ([a-f0-9 ]+)\r?$',src)
        need(len(matches)==1 and len(matches[0].split())==n,'record '+label+mark)
        return tuple(int(t,16) for t in matches[0].split())
    a=fields(row['worker'],'A',9)
    b=fields(row['worker'],'B',17)
    pid=a[0]
    need(a==b[:9]==(pid,64,1,4,words[0],0,3,4,val),'first pair '+label)
    sentinel=0x5ca789bd
    need(b[9:]==((0,5,0,sentinel,5,sentinel,4,sentinel) if label=='old' else (1,0,4,words[1],0,3,4,val)),'second pair '+label)
    exe='hold.exe' if label in ('control','old') else 'read.exe'
    need('PE source path: '+root(key)+exe in row['worker'],'path')
    need('W8_TASK pid='+num(pid)+' owner='+app['product']+' generation='+num(gen) in segment,'identity '+label)
    need('M142_ROOT_EXIT pid='+num(pid)+' code='+num(0) in segment,'exit')
    if exe=='hold.exe':
        need(fields(row['initial'],'A',9)==a and '\nB ' not in row['initial'],'active')
        check(row['active'],'a1',1)
        check(row['active'],'b',1)
        if label=='old':
            tr=row['transition']
            need((tr['root'],tr['symbol'],tr['before'],tr['after'])==(root(key)[:-1],'app_generation1410',0,1),'reservation')
            need(root(key)[:-1] in tr['trace'] and 'rsi = 0x0000000000000000' in tr['trace'] and 'rsi = 0x0000000000000001' in tr['trace'],'reservation inputs')
            check(row['advanced'],'a1',1,True)
            check(row['advanced'],'b',1)
    return dict(pid=pid,app=key,generation=gen,first=a[2:],second=b[9:])
jobs=[['review-a1','install-a1','review-b','install-b','control','peer1'],['remove','peer2','review-a2','install-a2','new','peer3'],['cold','peer4'],['old','fresh','peer5']]
def verify(d,logs):
    need(d['iso']==base['iso']==pin['iso'] and d['build']==base['build']==pin['build'],'media')
    need(d['proof']['source_sha256']==d['proof']['clone_sha256']==base['disk'],'clone')
    need(d['baselineHash']==d['liveClone']['source_sha256']==d['liveClone']['clone_sha256'],'control clone')
    for log in logs:healthy(log)
    need('M6_INSTALL_PASS' in logs[0],'installation')
    for k,item in fixture.items():
        need(item['sha256']==sha((w/'inputs'/(k+'.msi')).read_bytes()),'MSI')
        present(d['before'],'/Users/Owner/Downloads/'+k+'.msi',item['sha256'])
    need(root('a1')==root('a2')!=root('b'),'identity')
    need(fixture['a1']['component']==fixture['a2']['component']!=fixture['b']['component'],'component identity')
    for exe in ('read.exe','hold.exe'):
        need(len({x['files'][exe] for x in fixture.values()})==1,'same readers')
    for field in ('value','salt','sha256'):need(len({item[field] for item in fixture.values()})==3,field)
    reports={};headers={}
    a=None;peer=False;advanced=False
    def state(disk):
        if a:
            result=check(disk,a,int(a[1]),advanced)
            need(headers.setdefault(a,result)==result,'A receipt')
        else:absent(disk,root('a1')[:-1])
        if peer:
            result=check(disk,'b',1)
            need(headers.setdefault('b',result)==result,'B receipt')
        else:absent(disk,root('b')[:-1])
    for boot,labels in enumerate(jobs,1):
        if boot==4:a='a1'
        state(d['boot%d-begin'%boot])
        log=logs[boot]
        need('M7_DESKTOP_READY build='+pin['build'] in log,'desktop')
        need('M8_JOB_FAILED' not in log and log.count('M8_JOB_DONE')==len(labels),'jobs')
        end=0
        for label in labels:
            row=d[label]
            need(row['boot']==boot and end<=row['start']<row['end']<=len(log),'interval')
            end=row['end']
            segment=log[row['start']:end]
            need('M8_JOB_DONE code='+num(0) in segment,'done')
            if label=='install-b':peer=True
            if label.startswith('install-a'):a=label[-2:]
            if label=='remove':a=None
            if label=='old':advanced=True
            state(row['disk'])
            if label.startswith(('review','install','remove')):continue
            key='b' if label.startswith('peer') else a
            reports[label]=observed(row,label,key,2 if label=='fresh' else int(key[-1]) if key!='b' else 1,segment)
        state(d['boot%d-end'%boot])
    need(reports['old']['pid']!=reports['fresh']['pid'],'process reuse')
    return dict(media=pin,headers=headers,observations=reports,logs=len(logs),io1117=0)
d=read('trial/observation.json')
logs=[text('base/install.log')]+[text('trial/boot%d.log'%i) for i in range(1,5)]
print(json.dumps(verify(d,logs),indent=2))

for label in ['control','new','cold','old','fresh','peer5']:
    key='b' if label.startswith('peer') else 'a1'
    need(raw(d[label]['disk'],counter(key))==(w/'trial'/(label+'.bin')).read_bytes(),'raw export')
rejected=[]
def mutation(name,fn):
    tmp=copy.deepcopy(d)
    l=logs[:]
    fn(tmp,l)
    try:verify(tmp,l)
    except ValueError:rejected.append(name);return
    raise RuntimeError(name)
def corrupt(record,index):
    line=re.search(r'(?m)^B ([0-9a-f ]+)',record['worker'])
    vals=line[1].split()
    vals[index]='%08x'%(int(vals[index],16)^1)
    record['worker']=record['worker'].replace(line[1],' '.join(vals))
for tag,i in [('old',9),('old',10),('old',11),('old',12),('old',13),('old',14),('old',15),('old',16),('fresh',12),('fresh',16),('control',12),('new',16),('cold',12),('peer4',16)]:
    mutation(tag+' word '+str(i),lambda v,l:corrupt(v[tag],i))
mutation('generation disk',lambda v,l:v['new']['disk']['hashes'][counter('a1')].update(hex='00'*8))
mutation('registry',lambda v,l:v['cold']['disk']['hashes'].pop(next(p for p,r in v['cold']['disk']['hashes'].items() if p.startswith(root('a2')+'.Engacer/Registry/') and r['size']==1556)))
mutation('missing peer',lambda v,l:v['peer2']['disk']['files'].remove(root('b')+'read.exe'))
mutation('install generation',lambda v,l:v['old']['transition'].update(after=0))
mutation('wrong ISO',lambda v,l:v.update(iso='0'*64))
mutation('storage error',lambda v,l:l.__setitem__(2,l[2]+'\nERROR_IO_DEVICE 1117\n'))
print('Rejected',len(rejected),'changes',rejected)

