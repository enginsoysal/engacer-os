from pathlib import Path
import hashlib,json,re,sys,copy
w=Path(__file__).resolve().parent
iso='8e7d1fac05fc799cee33e61e9562aa65ffac2f5f0d88c8e54675b62fd278f548'
build='2c94723400b26a0818af0527bde5ff0d'
pinned={'firefox':('6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681',95924224),'thunderbird':('c65166a95d33b6e8b677f15ab94aebe4c57e50ef3c87ae200e3833a74a33d7fb',74743808)}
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
    notice='Unsupported MSI action type 3074. No installation was started.'
    need(obs['app']['notice']==notice and notice in obs['worker'] and 'Mapped Engacer service image: msi.dll' in obs['worker'],'notice')
    pos=0
    for part in ('M7_DESKTOP_READY build='+build,'M125_LOCATION native /Users/Owner/Downloads','M11_SELECTION','M11_SELECTION','M8_CPL3_CREATED command=0x0000000000000001','Reading the selected original MSI package.',notice.rstrip('.'),'M142_ROOT_EXIT','M8_JOB_FAILED code=0x0000000000000001'):
        pos=log.find(part,pos)
        need(pos>=0,'missing '+part)
        pos+=len(part)
    need(log.count('M8_CPL3_CREATED')==1 and 'M8_JOB_DONE' not in log and log.count('M8_JOB_FAILED')==1,'job accounting')
def verify():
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
        for key in ['input','notification','output','proof','alarm','job','launch','success']:
            changed=copy.deepcopy(obs)
            text=log
            if key=='input':changed['sha256']='0'*64
            elif key=='notification':changed['app']['notice']=''
            elif key=='output':changed['after']['files'].append('/Applications/Windows/test/product.bin')
            elif key=='proof':changed['proof']['clone_sha256']='0'*64
            elif key=='alarm':text+='\nError 1117\n'
            elif key=='job':text=text.replace('M8_JOB_FAILED','M8_JOB_DONE')
            elif key=='launch':text+='\nM8_CPL3_CREATED\n'
            elif key=='success':text+='\nM8_JOB_DONE\n'
            try:check(name,base,changed,text)
            except ValueError:negatives.append(key)
            else:raise ValueError('accepted '+key)
        print(name,'rejection reproduced, no installed paths, storage alarm absent, rejected mutations',negatives)
    names=set()
    for line in (w/'SHA256SUMS').read_text().splitlines():
        checksum,path=line.split('  ')
        need(sha(w/path)==checksum,'integrity '+path)
        names.add(path)
    for name in pinned:
        for filename in ['guest.log','observation.json','compare.json','blocked.png','downloads.png']:
            need(name+'/'+filename in names,filename)
    print('verified',len(names),'checksums')
if __name__=='__main__':verify()
