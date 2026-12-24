from pathlib import Path
import hashlib,json,re,sys,copy
w=Path(__file__).resolve().parent
import json
pin=json.loads((w/'pin.json').read_bytes())
iso,build=pin['iso'],pin['build']
pinned={'firefox':('6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681',95924224),'thunderbird':('c65166a95d33b6e8b677f15ab94aebe4c57e50ef3c87ae200e3833a74a33d7fb',74743808)}
cases=json.loads((w/'fixtures.json').read_bytes())
expected_streams={
 'firefox':('a33f62ee551ff8308edee0eb4078a14e3190d6da230c735317b1f390662c1816','i386','50450000','x86 EXE'),
 'thunderbird':('63a7035b1d1114791055ae0d138cd34411650383bb72766b6ce4d846fc66cae2','i386','50450000','x86 EXE'),
 'x64':('bc54277dab652c157caa9e3d24de9b1742d5e912473fd1b056ba139fe0bde342','x86_64','50450000','x64 EXE'),
 'invalid':('e3085e63f65f55d51850abc0ad7ed2abe2726983d7b7da43de2c88f2cc303588',None,'58580000','invalid EXE header'),
 'missing':(None,None,None,'source unavailable')
}
def verify_fixtures():
    need(set(cases)==set(expected_streams),'fixture coverage')
    need(len({c['sha256'] for c in cases.values()})==5,'distinct inputs')
    for key,c in cases.items():
        if key in pinned:
            need(pinned[key]==(c['sha256'],c['bytes']),'original')
        else:
            need(c['bytes']==cases['firefox']['bytes'],'input size control')
            pinned[key]=(c['sha256'],c['bytes'])
        rows=c['actions']
        need(len(rows)==4 and all(r[1:]==['3074','WrappedExe'] for r in rows),'MSI action')
        st=c['stream']
        need((st is None)==(key=='missing'),'missing source')
        if st is not None:
            need((st['sha256'],st['llvm'],st['sig'])==expected_streams[key][:3],'PE stream')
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
    need(obs['buttons'].count(12003)==int(ok) and 12001 not in obs['buttons'],'install confirmation')
    need('Mapped Engacer service image: msi.dll' in obs['worker'],'worker')
    if ok:
        notice='Read-only MSI preview complete. No installation was performed.'
        need('M147_NATIVE_MSI_READ_ONLY_PLAN_PASS' in obs['worker'] and '7-Zip' in obs['worker'],'preview')
        need(obs['app']['notice']=='Installer reviewed. You can now confirm installation.' and 'Unsupported MSI' not in obs['worker'],'confirmation')
    else:
        notice=f'Unsupported MSI action type 3074 ({expected_streams[name][3]}). No installation was started.'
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
        for key in ['input','notification','output','proof','alarm','classification','consent','job','launch','success']:
            changed=copy.deepcopy(obs)
            text=log
            if key=='input':changed['sha256']='0'*64
            elif key=='notification':changed['app']['notice']='Unsupported MSI' if name=='seven' else ''
            elif key=='output':changed['after']['files'].append('/Applications/Windows/test/product.bin')
            elif key=='proof':changed['proof']['clone_sha256']='0'*64
            elif key=='alarm':text+='\nError 1117\n'
            elif key=='classification':
                if name=='seven':changed['worker']='Mapped Engacer service image: msi.dll'
                else:
                    prior=expected_streams[name][3]
                    wrong='x64 EXE' if prior=='x86 EXE' else 'x86 EXE'
                    changed['app']['notice']=obs['app']['notice'].replace(prior,wrong)
                    changed['worker']=obs['worker'].replace(prior,wrong)
                    text=text.replace(prior,wrong)
            elif key=='consent':changed['buttons']=[12003] if name!='seven' else []
            elif key=='job':text=text.replace('M8_JOB_DONE','M8_JOB_FAILED') if name=='seven' else text.replace('M8_JOB_FAILED','M8_JOB_DONE')
            elif key=='launch':text+='\nM8_CPL3_CREATED\n'
            elif key=='success':text+='\nM8_JOB_DONE\n'
            try:check(name,base,changed,text)
            except ValueError:negatives.append(key)
            else:raise ValueError('accepted '+key)
        print(name,'preview offered' if name=='seven' else expected_streams[name][3],'no installation or storage alarm, rejected mutations',negatives)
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
