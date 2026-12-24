from pathlib import Path
import hashlib,json,re,sys,copy
w=Path(__file__).resolve().parent
import json
pin=json.loads((w/'pin.json').read_bytes())
iso,build=pin['iso'],pin['build']
pinned={'firefox':('6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681',95924224),'thunderbird':('c65166a95d33b6e8b677f15ab94aebe4c57e50ef3c87ae200e3833a74a33d7fb',74743808)}
cases=json.loads((w/'fixtures.json').read_bytes())
# Model the vendor's four mutually exclusive options directly. No guest code
# or guest observations are used to derive this reference.
def expected(name):
    if name in ('none','invalid','unresolved','seven'):return []
    c=cases[name]
    p=c['properties'].copy()
    default='__DEFAULT__'
    if p['EXTRACT_DIR']!=default:act='RunExtractOnly'
    elif p['INSTALL_DIRECTORY_NAME']!=default:act='RunInstallDirName'
    elif p['INSTALL_DIRECTORY_PATH']!=default:act='RunInstallDirPath'
    else:act='RunInstallNoDir'
    def row(action):
        seq=next(x[2] for x in c['sequence'] if x[0]==action)
        target=c['actions'][action][2]
        args=re.sub(r'\[([A-Z_]+)\]',lambda m:p[m[1]],target)
        need('[' not in args and args.isascii(),'fixture formatting subset')
        return (seq,action,args)
    rows=[row(act)]
    if name in ('ordered','late'):
        prop,value=c['actions']['SetAfterCapture'][1:]
        p[prop]=value
        need(len(row(act)[2])!=len(rows[0][2]),'distinguishable late property')
        if name=='ordered' and p['EXTRACT_DIR']==default:
            rows.append(row('CheckAfterCapture'))
    return rows
def verify_fixtures():
    need(set(cases)=={'firefox','thunderbird','path','name','extract','late','ordered','none','invalid','unresolved'},'fixture coverage')
    need(len({c['sha256'] for c in cases.values()})==10,'distinct inputs')
    default='__DEFAULT__'
    core=[['RunExtractOnly','EXTRACT_DIR <> "__DEFAULT__"','1601'],
          ['RunInstallDirName','(INSTALL_DIRECTORY_NAME <> "__DEFAULT__") AND (EXTRACT_DIR = "__DEFAULT__")','1602'],
          ['RunInstallDirPath','(INSTALL_DIRECTORY_PATH <> "__DEFAULT__") AND (INSTALL_DIRECTORY_NAME = "__DEFAULT__") AND (EXTRACT_DIR = "__DEFAULT__")','1603'],
          ['RunInstallNoDir','(INSTALL_DIRECTORY_PATH = "__DEFAULT__") AND (INSTALL_DIRECTORY_NAME = "__DEFAULT__") AND (EXTRACT_DIR = "__DEFAULT__")','1604']]
    for name,c in cases.items():
        if name in ('firefox','thunderbird'):
            need(pinned[name]==(c['sha256'],c['bytes']),'original')
        else:
            pinned[name]=(c['sha256'],c['bytes'])
            need(c['bytes']==cases['firefox']['bytes'],'input length')
            actions=copy.deepcopy(cases['firefox']['actions'])
            if name=='unresolved':actions['RunInstallNoDir'][2]='/target=[#MissingFile]'
            need(all(c['actions'][k]==v for k,v in actions.items()),'control targets')
        need(c['stream']==('63a7035b1d1114791055ae0d138cd34411650383bb72766b6ce4d846fc66cae2' if name=='thunderbird' else 'a33f62ee551ff8308edee0eb4078a14e3190d6da230c735317b1f390662c1816'),'source')
        reference=copy.deepcopy(core)
        if name=='invalid':reference[0][1]='EXTRACT_DIR = ('
        if name=='none':
            for r in reference:r[1]='0'
        if name in ('late','ordered'):
            reference.append(['SetAfterCapture','1','1605'])
            need(c['actions']['SetAfterCapture']==['51','EXTRACT_DIR',default],'setter')
        if name=='ordered':
            reference.append(['CheckAfterCapture','EXTRACT_DIR = "__DEFAULT__"','1606'])
            need(c['actions']['CheckAfterCapture']==['3074','WrappedExe','/check=[EXTRACT_DIR]'],'second')
        rows=[[a,' '.join(b.split()),n] for a,b,n in c['sequence']]
        need(rows==reference,'sequence and conditions')
        need(all(c['actions'][a][:2]==['3074','WrappedExe'] for a,b,n in core),'MSI type')
        custom={'path':'INSTALL_DIRECTORY_PATH','name':'INSTALL_DIRECTORY_NAME','extract':'EXTRACT_DIR','late':'EXTRACT_DIR','ordered':'EXTRACT_DIR'}.get(name)
        for prop in ['INSTALL_DIRECTORY_PATH','INSTALL_DIRECTORY_NAME','EXTRACT_DIR']:
            val=c['properties'][prop]
            need((' ' in val) if prop==custom else val==default,'directory input')
    pinned['seven']=('6dc822569e777d9a3ecd5ffcbc22b55600af87e6c5d9810a64e8566cf5a4af9f',2003456)

def sha(f):
    with f.open('rb') as fp:return hashlib.file_digest(fp,'sha256').hexdigest()
def need(x,message):
    if not x:raise ValueError(message)
def read(path):return json.loads(path.read_bytes())
def check_log(log):
    need('ENGINE_OS_KERNEL_ENTRY build='+build in log,'build')
    need(not re.search(r'QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE',log,re.I),'storage')
def check_base(base,log):
    check_log(log)
    need('M6_INSTALL_PASS' in log,'OS installation')
    need(base['empty']=='a7c744c13cc101ed66c29f672f92455547889cc586ce6d44fe76ae824958ea51','empty disk')
    need(base['iso']==iso and base['build']==build,'base')
    need(not any(k.lower().startswith('/applications/windows/') or k.lower().endswith('.msi') for k in base['files']),'preinstalled')
def check(name,base,obs,log):
    check_log(log)
    need(obs['iso']==iso and obs['build']==build,'media')
    need(obs['proof']['source_sha256']==obs['proof']['clone_sha256']==base['disk'],'clone')
    need((obs['sha256'],obs['bytes'])==pinned[name],'input')
    need(obs['before']['msi']==obs['after']['msi']==obs['sha256'],'changed MSI')
    need(obs['target']==obs['app']['path']=='/Users/Owner/Downloads/input.msi','selected')
    need(sorted(base['files']+[obs['target']])==obs['before']['files'],'extra input')
    need(not obs['installed'] and not any(k.lower().startswith('/applications/windows/') for k in obs['after']['files']),'installed')


    need(obs['before']['files']==obs['after']['files'] and not obs['added'] and not obs['removed'],'changed paths')
    ok=name=='seven'
    records=expected(name)
    planned=['MSI planned EXE sequence='+seq+' action='+act+' argument-bytes='+str(len(arg.encode())) for seq,act,arg in records]
    observed=[line for line in obs['worker'].splitlines() if 'MSI planned EXE' in line]
    need(observed==planned,'selection or captured byte count')
    for seq,act,arg in records:
        need(arg not in obs['worker'] and arg not in log,'raw arguments')
    need(obs['buttons'].count(12003)==int(ok) and 12001 not in obs['buttons'],'install confirmation')
    need('Mapped Engacer service image: msi.dll' in obs['worker'],'worker')
    if ok:
        notice='Read-only MSI preview complete. No installation was performed.'
        need('M147_NATIVE_MSI_READ_ONLY_PLAN_PASS' in obs['worker'] and '7-Zip' in obs['worker'],'preview')
        need(obs['app']['notice']=='Installer reviewed. You can now confirm installation.' and 'Unsupported MSI' not in obs['worker'],'confirmation')
    else:
        if name=='none':notice='No embedded EXE action selected. No installation was started.'
        elif name=='invalid':notice='MSI action name or condition is invalid/unsupported.'
        elif name=='unresolved':notice='Cannot format MSI executable arguments.'
        else:notice='MSI 3074 (x86 EXE) planned '+records[0][1]+'. Execution unsupported.'
        need(obs['app']['notice']==notice and notice in obs['worker'],'notice')
    ending='M8_JOB_DONE code=0x0000000000000000' if ok else 'M8_JOB_FAILED code=0x0000000000000001'
    pos=0
    for part in ('M7_DESKTOP_READY build='+build,'M125_LOCATION native /Users/Owner/Downloads','M11_SELECTION','M11_SELECTION','M8_CPL3_CREATED command=0x0000000000000001','Reading the selected original MSI package.',notice.rstrip('.'),'M142_ROOT_EXIT',ending):
        pos=log.find(part,pos)
        need(pos>=0,'missing '+part)
        pos+=len(part)
    need(log.count('M8_CPL3_CREATED')==1 and log.count('M8_JOB_DONE')==int(ok) and log.count('M8_JOB_FAILED')==int(not ok),'job accounting')
def verify():
    verify_fixtures()
    base=read(w/'base/base.json')
    check_base(base,(w/'base/install.log').read_text(encoding='utf8'))
    for name in pinned:
        root=w/name
        obs=read(root/'observation.json')
        log=(root/'guest.log').read_text(encoding='utf8')
        check(name,base,obs,log)
        comp=read(root/'compare.json')
        first,last=comp['original'],comp['after']
        need(set(first)|{obs['target']}==set(last) and last[obs['target']]==obs['sha256'],'contents')
        need(sorted(k for k in first if first[k]!=last[k])==comp['changed']==['/System/Settings/firstboot11-Owner.bin'],'base changes')
        need(obs['before']['generation']+1==obs['after']['generation'],'generation')
        negatives=[]
        keys=['input','notification','output','proof','alarm','classification','consent','job','launch','success']
        if expected(name):keys+=['sequence','bytes','action']
        if len(expected(name))>1:keys+=['order']
        for key in keys:
            changed=copy.deepcopy(obs)
            text=log
            if key=='input':changed['sha256']='0'*64
            elif key=='notification':changed['app']['notice']='Unsupported MSI' if name=='seven' else ''
            elif key=='output':changed['after']['files'].append('/Applications/Windows/test/product.bin')
            elif key=='proof':changed['proof']['clone_sha256']='0'*64
            elif key=='alarm':text+='\nError 1117\n'
            elif key=='classification':changed['worker']+='\nMSI planned EXE sequence=999 action=Unplanned argument-bytes=0\n'
            elif key=='sequence':changed['worker']=re.sub('sequence=[0-9]+','sequence=999',obs['worker'],1)
            elif key=='bytes':changed['worker']=re.sub('argument-bytes=[0-9]+','argument-bytes=0',obs['worker'],1)
            elif key=='action':changed['worker']=re.sub('action=[A-Za-z]+','action=Other',obs['worker'],1)
            elif key=='order':changed['worker']='\n'.join(reversed(obs['worker'].splitlines()))
            elif key=='consent':changed['buttons']=[12003] if name!='seven' else []
            elif key=='job':text=text.replace('M8_JOB_DONE','M8_JOB_FAILED') if name=='seven' else text.replace('M8_JOB_FAILED','M8_JOB_DONE')
            elif key=='launch':text+='\nM8_CPL3_CREATED\n'
            elif key=='success':text+='\nM8_JOB_DONE\n'
            try:check(name,base,changed,text)
            except ValueError:negatives.append(key)
            else:raise ValueError('accepted '+key)
        print(name,'preview offered' if name=='seven' else [(seq,act,len(arg.encode())) for seq,act,arg in expected(name)],'no installation or storage alarm, rejected mutations',negatives)
    names=set()
    for line in (w/'SHA256SUMS').read_text().splitlines():
        checksum,path=line.split('  ')
        need(sha(w/path)==checksum,'integrity '+path)
        names.add(path)
    for name in pinned:
        for filename in ['guest.log','observation.json','compare.json','outcome.png','downloads.png']:
            need(name+'/'+filename in names,filename)
    for rel in ['base/base.json','base/install.log','base/installed.png','fixtures.py','fixtures.json','pin.json','base.py','trial.py','compare.py','run.py','verify.py']:
        need(rel in names,'missing checksum '+rel)
    print('verified',len(names),'checksums')
if __name__=='__main__':verify()
