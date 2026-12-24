"""Offline X13 cross-check. Does not launch QEMU or claim guest authenticity."""
from hashlib import sha256
from pathlib import Path
from struct import unpack,unpack_from,pack
from copy import deepcopy
import json,re,sys
def sha(data):return sha256(data).hexdigest()
def fnv(data):
    h=2166136261
    for b in data:h=((h^b)*16777619)&0xffffffff
    return h
def require(valid,reason):
    if not valid:raise ValueError(reason)
def pe(blob):
    def u32(i):return unpack_from('<I',blob,i)[0]
    hdr=u32(60)
    require(blob[:2]==b'MZ' and blob[hdr:hdr+6]==b'PE\0\0\x64\x86' and blob[hdr+24:hdr+26]==b'\x0b\x02','AMD64 PE32+')
    def offset(rva):
        start=hdr+24+unpack_from('<H',blob,hdr+20)[0]
        for j in range(unpack_from('<H',blob,hdr+6)[0]):
            va,n,p=unpack_from('<III',blob,start+j*40+12)
            if va<=rva<va+n:return p+rva-va
        raise ValueError('bad section')
    def z(i):return blob[i:blob.index(b'\0',i)].decode()
    table=u32(hdr+24+120)
    imports={}
    if table:
        p=offset(table)
        while u32(p+12):
            dll=z(offset(u32(p+12))).lower()
            names=imports[dll]=[]
            q=offset(u32(p) or u32(p+16))
            while u32(q):
                names.append(z(offset(u32(q))+2))
                q+=8
            p+=20
    return imports
def inspect(path,baseline=None):
    def raw(n):return (path/n).read_bytes()
    def load(n):return json.loads(raw(n+'.json'))
    data=load('inputs/fixtures')
    leaf=data['name']
    src=load('source')
    pin=src['pin']
    require(load('verified')['pin']==load('cancelled')['pin']==pin,'build mismatch')
    clone=load('positive-source')
    require(src['proof']['source_sha256']==src['proof']['clone_sha256'] and
            clone['source_sha256']==clone['clone_sha256']==load('cancelled')['disk'],'clone mismatch')
    require(len(set(data['values'].values()))==2,'export collision')
    A,B,G=['/Applications/Windows/'+data[k]['guid'] for k in ('alpha','beta','gamma')]
    C=A+'/Dependencies/'+data['gamma']['guid']
    require(load('verified')['component']==C,'component root')
    R='/.Engacer/DependencyRequest.bin'
    stages=['installed','classified','cancelled','cold','added','resolved']
    disks={k:load(k+'-files') for k in stages}
    names={'probe.exe':'exe/generation-probe.exe','required.exe':'BundleIdentity.exe','bad.exe':'NoSuchExport.exe'}
    binaries={}
    inputs={}
    for app,root,files in [('alpha',A,names),('beta',B,{**names,leaf:'peer/'+leaf}),('gamma',C,{leaf:'own/'+leaf})]:
        digest=data[app]['msi']
        require(sha(raw('inputs/'+app+'.msi'))==digest,app+' MSI hash')
        inputs['/Users/Owner/Downloads/'+app+'.msi']=digest
        for name,f in files.items():
            body=raw('inputs/'+f)
            imports=pe(body)
            if name=='probe.exe':require('LoadLibraryW' in imports['kernel32.dll'] and leaf not in imports and leaf.encode('utf-16le') in body,'dynamic import')
            if name in ['required.exe','bad.exe']:require(imports[leaf]==[f[:-4]],name+' static import')
            require(sha(body)==data[app]['files'][name],name+' fixture hash')
            binaries[root+'/'+name]=body
    controls={n.stem[:-9]:json.loads(n.read_bytes()) for n in path.glob('*-controls.json')}
    outputs={k.stem:k.read_text(encoding='utf8') for k in path.glob('*.txt')}
    statuses={'normal':'DDDD','classification':'DDFF','cancel':'D','cold':'D','positive':'DD','resolved':'DD'}
    logs={k:(path/(k+'.log')).read_text(encoding='utf8',errors='replace') for k in statuses}
    record=raw('classified-alpha.bin')
    tickets={k:raw(k+'-ticket.bin') for k in ('cancel','install')}
    if baseline:
        def old(n):return json.loads((baseline/(n+'.json')).read_bytes())
        require(old('source')['pin']['iso']!=pin['iso'],'same ISO used for baseline')
        require(old('installed-files')==old('classified-files'),'baseline changed')
        require((baseline/'inputs/fixtures.json').read_bytes()==raw('inputs/fixtures.json'),'different MSI set')
        for app in ('alpha','beta','gamma'):
            require(old('installed-files')['/Users/Owner/Downloads/'+app+'.msi']==data[app]['msi'],'baseline MSI')
        for k in ('normal','classification'):require(old(k+'-1117')==[],'baseline storage')
        for k in ('required-owner','optional-owner','symbol-owner','peer-owner'):
            require(12308 not in old(k+'-controls'),'baseline assistance')
        previous=(baseline/'required.txt').read_text(encoding='utf8')
        require('App dependency request:' not in previous and leaf+'!BundleIdentity' in previous,'baseline failure')
        for k in ('optional','missing-symbol','peer-static'):
            require((baseline/(k+'.txt')).read_text(encoding='utf8')==outputs[k],k+' baseline change')
    def validate(states,ui,txt,serial,request,tickets):
        init=states['installed']
        for k,log in serial.items():
            require('M7_DESKTOP_READY build='+pin['build'] in log,k+' build')
            require(load(k+'-1117')==[] and not re.search(r'QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE',log,re.I),k+' storage')
            require(''.join(re.findall('M8_JOB_([DF])',log))==statuses[k],k+' job status')
            expected={'classification':[A,B,B,A],'cold':[B],'resolved':[A,B]}.get(k,[])
            if expected:
                tasks=re.findall(r'W8_TASK pid=\S+ owner=(\S+) generation=0x([0-9a-f]+)',log)
                require([owner for owner,gen in tasks]==[x.split('/')[-1] for x in expected] and
                        all(int(gen,16)==1 for _,gen in tasks),k+' execution owners')
        for s in stages:
            rows=states[s]
            require(all(rows.get(k)==v for k,v in inputs.items()),s+' MSI mismatch')
            for k,body in binaries.items():
                if s not in ('added','resolved') and k.startswith(C+'/'):continue
                require(rows[k]==sha(body),s+' installed file')
            require(B+R not in rows,'peer request')
        require(A+R not in init and states['classified']=={**init,A+R:sha(request)},'request scope')
        require(states['classified']==states['cancelled']==states['cold'],'cancel changed files')
        for label in ('cancelled','cold','added'):require(raw(label+'-alpha.bin')==request and states[label][A+R]==sha(request),'persisted request')
        require(states['added'][C+'/.EngacerMSI/source.msi']==data['gamma']['msi'],'component MSI')
        require(states['resolved']=={k:v for k,v in states['added'].items() if k!=A+R},'only request removed')
        require(A+R not in states['resolved'] and all(states['resolved'].get(k)==v for k,v in init.items()),'clear scope')
        require(all(k in init or k.startswith(C+'/') for k in states['resolved']),'extra file')
        gen,owner,name,machine,*parts=unpack('<Q65s3x96s6I4x',request)
        expected=sha(b'/Users/Owner\0'+data['alpha']['guid'].encode()+b'\0'+pack('<Q',gen))
        require(gen>0 and owner.split(b'\0')[0].decode()==expected and init['/Data/Windows/InstallGenerations/'+data['alpha']['guid']]==sha(pack('<Q',gen)),'owner')
        require(name.split(b'\0')[0].decode()==leaf and machine==0x8664 and parts==[0xffffffff,0,0,0,126],'request data')
        for k,t in tickets.items():
            review=raw(k+'-review.bin')
            require(review[68:100].hex()==data['gamma']['msi'] and review[580:620].split(b'\0')[0].decode()==data['gamma']['guid'],'review identity')
            require(t[:256].split(b'\0')[0].decode()==A and t[256:512].split(b'\0')[0]==b'/Users/Owner' and unpack_from('<QII',t,512)==(gen,1,2) and t[632:752]==request[76:196],'ticket')
        for k in ('required-owner','cancel-selected','requested-after-cancel','install-selected'):require(12308 in ui[k],k+' did not offer help')
        for k in ('optional-owner','symbol-owner','peer-owner','other','other-after-cancel','cleared','peer-clear'):require(12308 not in ui[k] and 12301 in ui[k],k+' unexpected help')
        for k in ui:
            header=raw(k+'-selection.bin')
            root=B if k in ('symbol-owner','peer-owner','other','other-after-cancel','peer-clear') else A
            require(unpack_from('<III',header)==(2,1,0) and header[100:356].split(b'\0')[0].decode()==root,k+' selected product')
        for label in ('cancel','install'):
            delta=load(label+'-picker-changes')
            require(set(delta)<={'/Users/Owner/AppData/file-dialogs12.bin'},label+' unexpected picker writes')
        back=load('back')
        require(12003 not in back['actions'] and 12308 in back['actions'] and 'M8_CPL3_CREATED' not in back['log'],'back')
        def check(k,files,result):
            text=txt[k]
            require(re.findall(r'^PE source path: (.*)$',text,re.M)==files,k+' mapped paths')
            require(re.findall(r'source-fnv32=(\d+)',text)==[str(fnv(binaries[p])) for p in files],k+' mapped bytes')
            if result:require('READ '+result+'\nENTERED AND COMPLETED\n' in text,k+' observed result')
            else:require('READ ' not in text and 'ENTERED AND COMPLETED' not in text and load(k+'-failed')==dict(code=1,state=3),k+' failed')
            require(('App dependency request:' in text)==(k=='required'),k+' assistance')
        check('optional',[A+'/probe.exe'],'E 0000007e')
        for k in ['peer-static','peer-after-cancel','peer-final']:check(k,[B+'/required.exe',B+'/'+leaf],'S %08x'%data['values']['peer'])
        check('missing-symbol',[B+'/bad.exe',B+'/'+leaf],None)
        require(leaf+'!NoSuchExport' in txt['missing-symbol'],'missing symbol')
        check('required',[A+'/required.exe'],None)
        require('App dependency request: '+A in txt['required'] and 'component='+leaf in txt['required'],'required diagnostic')
        check('bound',[A+'/required.exe',C+'/'+leaf],'S %08x'%data['values']['own'])
    observations=[disks,controls,outputs,logs,record,tickets]
    validate(*observations)
    checks={}
    def change(n,k,v):
        x=deepcopy(observations)
        x[n][k]=v
        return x
    for name,args in [
        ('optional erroneously succeeds',change(2,'optional',outputs['optional'].replace('0000007e','00000000'))),
        ('peer assistance',change(1,'peer-owner',controls['peer-owner']+[12308])),
        ('wrong owner',change(5,'install',B.encode()+tickets['install'][len(B):])),
        ('cancelled request lost',change(0,'cancelled',disks['installed'])),
        ('wrong DLL',change(2,'bound',outputs['bound'].replace(C,B))),
        ('storage error',change(3,'cold',logs['cold']+'\nM8_JOB_FAILED code=0x000000000000045d\n'))]:
        try:validate(*args)
        except ValueError as e:checks[name]=str(e)
        else:raise ValueError('mutation accepted: '+name)
    return dict(pin=pin,mutationsRejected=checks)
if __name__=='__main__':print(json.dumps(inspect(*map(Path,sys.argv[1:])),indent=2))

