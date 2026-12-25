"""Offline cross-checks of the independently captured X18 observations."""
from pathlib import Path
import copy,hashlib,json,re
w=Path(__file__).resolve().parent
def read(p):return json.loads((w/p).read_bytes())
def sha(f):
    with f.open('rb') as fp:return hashlib.file_digest(fp,'sha256').hexdigest()
def need(x,message):
    if not x:raise ValueError(message)
pin=read('pin.json')
cases=read('fixtures.json')
trials=['swap','thunderbird','firefox','rereview','reboot','refuse','none','seven']
staged=['firefox','thunderbird','rereview','reboot']
vendors={
    'firefox':('6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681',95924224,'{1294A4C5-9977-480F-9497-C0EA1E630130}','a33f62ee551ff8308edee0eb4078a14e3190d6da230c735317b1f390662c1816',95785328),
    'thunderbird':('c65166a95d33b6e8b677f15ab94aebe4c57e50ef3c87ae200e3833a74a33d7fb',74743808,'{18D4D2F4-B394-48A2-8886-9C68180CEAD5}','63a7035b1d1114791055ae0d138cd34411650383bb72766b6ce4d846fc66cae2',74626048)}
down='/Users/Owner/Downloads/'
target=down+'input.msi'
sp='/Data/Windows/InstallerStage'
gp='/Data/Windows/InstallGenerations'
welcome='/System/Settings/firstboot11-Owner.bin'
def check_fixtures():
    need(set(cases)=={'swap','none','firefox','thunderbird'},'fixture set')
    need(len(set(c['sha256'] for c in cases.values()))==4,'distinct MSI bytes')
    for key,c in cases.items():
        pin=vendors.get(key,vendors['firefox'])
        if key in vendors:need(c['sha256']==pin[0],'vendor MSI')
        need((c['bytes'],c['properties']['ProductCode'],c['stream'],c['stream_bytes'])==pin[1:],'vendor reference')
        need(c['actions']['RunInstallNoDir'][:2]==['3074','WrappedExe'],'NoImpersonate')
        need((c['properties']['INSTALL_DIRECTORY_NAME']!='__DEFAULT__')==(key=='swap'),'same-length change')
        if key=='none':need(len(c['sequence'])==4 and all(r[1]=='0' for r in c['sequence']),'no selected action')
def check_log(log):
    need('ENGINE_OS_KERNEL_ENTRY build='+pin['build'] in log,'build')
    need(not re.search(r'QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE|\b1117\b',log,re.I),'storage')
def check_base(base,log):
    check_log(log)
    need('M6_INSTALL_PASS' in log,'OS installation')
    need(base['empty']=='a7c744c13cc101ed66c29f672f92455547889cc586ce6d44fe76ae824958ea51','empty disk')
    need(base['iso']==pin['iso'] and base['build']==pin['build'],'base')
    need(not any(k.lower().startswith(('/applications/windows/','/data/windows/')) or k.lower().endswith('.msi') for k in base['files']),'preinstalled')
def check(name,base,obs,log):
    check_log(log)
    need(obs['iso']==pin['iso'] and obs['build']==pin['build'],'media')
    need(obs['proof']['source_sha256']==obs['proof']['clone_sha256']==base['disk'],'clone')
    key={'refuse':'firefox','rereview':'thunderbird','reboot':'thunderbird','swap':'firefox'}.get(name,name)
    oracle=cases.get(key,dict(sha256='6dc822569e777d9a3ecd5ffcbc22b55600af87e6c5d9810a64e8566cf5a4af9f',bytes=2003456))
    need(obs['sha256']==oracle['sha256'] and obs['bytes']==oracle['bytes'],'MSI input')
    review=obs['review']
    need(obs['target']==review['app']['path']==target,'source path')
    before=obs['before']
    need(sorted(base['files']+[target]+([down+'other.msi'] if name=='swap' else []))==before['files'],'extra input')
    need(before['hashes'][target]==dict(sha256=oracle['sha256'],size=oracle['bytes']),'disk source')
    need(review['disk']['files']==before['files'],'automatic staging')
    first=before['hashes']
    expected=review['disk']['hashes'].copy()
    need(first.keys()==expected.keys() and sorted(k for k in first if first[k]!=expected[k])==[welcome],'review altered unrelated files')
    need(review['buttons'].count(12003)==int(name=='seven') and 12001 not in review['buttons'],'install confirmation')
    need(review['buttons'].count(12015)==int(name not in ('seven','none')) and 12016 not in review['buttons'],'stage controls')
    need('Mapped Engacer service image: msi.dll' in review['worker'],'review worker')
    if name not in ('seven','none'):
        need('sequence=1604 action=RunInstallNoDir' in review['worker'],'planned action')
        need('Stage only copies the helper temporarily' in review['app']['notice'] and 'No execution or system rights' in review['worker'],'action notice')
    elif name=='none':need('No embedded EXE action selected' in review['app']['notice'],'empty plan')
    else:need('7-Zip' in review['worker'] and 'confirm installation' in review['app']['notice'],'positive control')
    last=review['disk']
    if name=='swap':
        old=first[down+'other.msi']
        need(old==dict(sha256=cases['swap']['sha256'],size=oracle['bytes']),'swap input')
        need(obs['selected']==[target] and obs['dialog']==0,'blocked rename')
        need('close any app using it before renaming' in obs['rename']['app']['notice'],'rename notice')
        need(obs['rename']['disk']==last==obs['returned']['disk'],'rename changed disk')
        need(obs['returned']['app']['path']==target and 12016 not in obs['returned']['buttons'],'unexpected stage')
    if name in staged:
        guid=oracle['properties']['ProductCode']
        counter=gp+'/'+guid
        path=sp+'/'+guid+'-1.tmp'
        dirs={'/Data/Windows',gp,sp}
        snap=obs['stage']['disk']
        need(obs['stage']['app']['notice']=='Temporary helper verified. Nothing executed or installed.','stage notice')
        need(12016 in obs['stage']['buttons'] and 12015 not in obs['stage']['buttons'],'cleanup offered')
        need(snap['files']==sorted(set(before['files'])|dirs|{counter,path}),'staging namespace')
        expected[counter]=dict(size=8,sha256=hashlib.sha256((1).to_bytes(8,'little')).hexdigest(),counter=1)
        expected[path]=dict(size=oracle['stream_bytes'],sha256=oracle['stream'],equal_to_7zip_stream=True)
        need(snap['hashes']==expected and snap['generation']>last['generation'],'staged bytes or identity')
        if name=='reboot':
            need(obs['after']==snap and obs['cold_proof']['source_sha256']==obs['cold_proof']['clone_sha256'],'reboot clone')
            last=obs['cold']
        else:last=obs['cleanup']['disk']
        del expected[path]
        need(last['hashes']==expected and last['generation']>snap['generation'],'cleanup bytes')
        need(set(last['files']) in (set(snap['files'])-{path},set(snap['files'])-{path,sp}),'cleanup paths')
        if name!='reboot':need(12016 not in obs['cleanup']['buttons'],'stale cleanup')
        if name in ('firefox','thunderbird'):
            need(obs['cleanup']['app']['notice']=='Temporary helper removed.','cleanup message')
        if name=='rereview':
            need(obs['removed']['app']['notice']=='Temporary helper removed.','second cleanup message')
            need(12015 in obs['cleanup']['buttons'] and 'sequence=1604 action=RunInstallNoDir' in obs['cleanup']['worker'],'second selection')
            nxt=sp+'/'+guid+'-2.tmp'
            repeat=obs['second']['disk']
            need(repeat['files']==sorted(set(before['files'])|dirs|{counter,nxt}),'second generation path')
            expected[counter]=dict(size=8,sha256=hashlib.sha256((2).to_bytes(8,'little')).hexdigest(),counter=2)
            expected[nxt]=dict(size=oracle['stream_bytes'],sha256=oracle['stream'],equal_to_7zip_stream=True)
            need(repeat['hashes']==expected and repeat['generation']>last['generation'],'second generation')
            del expected[nxt]
            last=obs['removed']['disk']
            need(last['hashes']==expected and last['generation']>repeat['generation'],'second cleanup')
            need(set(last['files']) in (set(repeat['files'])-{nxt},set(repeat['files'])-{nxt,sp}),'second cleanup paths')
    if name!='reboot':need(obs['after']==last,'stopped disk mismatch')
    need('M7_DESKTOP_READY build='+pin['build'] in log and 'M125_LOCATION native /Users/Owner/Downloads' in log and log.count('M11_SELECTION')>=2,'Files interaction')
    need('M8_CPL3_CREATED command=0x0000000000000001' in log,'review job')
    need('M142_CHILD' not in log,'unexpected child process')
    count=1+int(name=='rereview')
    if name not in ('seven','none'):
        need(log.count('M8_JOB_FAILED code=0x0000000000000032')==count,'execution unsupported')
    need(log.count('M142_ROOT_EXIT')==count,'worker count')
    need(log.count('M8_CPL3_CREATED')==count and log.count('M8_JOB_DONE')==int(name=='seven') and log.count('M8_JOB_FAILED')==count-int(name=='seven'),'job accounting')
def verify():
    need(pin==dict(iso='2ad31dd4180f2c31d7613fe1d76fe1c53af7b0286571834078e81ed91f73c361',build='16bbc82f5821ee37797fa7c3d5f2b244',commit='051c1e2beed28d38a24976b1d0a84a1f467805d4'),'media pin')
    check_fixtures()
    base=read('base/base.json')
    check_base(base,(w/'base/install.log').read_text(encoding='utf8'))
    total=0
    for name in trials:
        obs=read(name+'/observation.json')
        log=(w/name/'guest.log').read_text(encoding='utf8')
        if name=='reboot':
            cold=(w/'reboot/cold.log').read_text(encoding='utf8')
            check_log(cold)
            need('M7_DESKTOP_READY build='+pin['build'] in cold and 'M8_CPL3_CREATED' not in cold,'cold restart')
        check(name,base,obs,log)
        negatives=[]
        keys=['notice','job','source','input','clone','iso','preconsent','extra','alarm','launch','controls','review','storage']
        if name in staged:keys+=['bytes','equals','generation','path','stale','residue']
        if name=='reboot':
            keys.remove('stale')
            keys.append('coldproof')
        if name=='rereview':keys+=['reuse']
        if name=='swap':keys+=['swap','denial']
        for key in keys:
            changed=copy.deepcopy(obs)
            text=log
            if key=='notice':changed['review']['app']['notice']='App installed.'
            elif key=='job':text+='\nM8_JOB_DONE\n'
            elif key=='source':changed['target']=''
            elif key=='input':changed['sha256']='0'*64
            elif key=='clone':changed['proof']['clone_sha256']='0'*64
            elif key=='iso':changed['iso']='0'*64
            elif key=='preconsent':changed['review']['disk']['files'].append(sp+'/bad.tmp')
            elif key=='extra':changed['after']['files'].append('/Applications/Windows/test/product.bin')
            elif key=='alarm':text+='\nError 1117\n'
            elif key=='launch':text+='\nM142_CHILD_EXIT\n'
            elif key=='controls':changed['review']['buttons'].append(12015)
            elif key=='review':changed['review']['worker']=''
            elif key=='storage':text+='\nstatus=0x0000045d\n'
            elif key=='coldproof':changed['cold_proof']['clone_sha256']='0'*64
            elif key=='reuse':changed['second']['disk']=obs['stage']['disk']
            elif key=='swap':changed['rename']['disk']['hashes'][target]=obs['before']['hashes'][down+'other.msi']
            elif key=='denial':changed['rename']['app']['notice']=''
            else:
                snap=changed['stage']['disk']
                path=next(k for k in snap['hashes'] if k.startswith(sp+'/'))
                token=next(k for k in snap['hashes'] if k.startswith(gp+'/'))
                if key=='bytes':snap['hashes'][path]['sha256']='0'*64
                if key=='equals':snap['hashes'][path]['equal_to_7zip_stream']=False
                if key=='generation':snap['hashes'][token]['counter']=2
                if key=='path':snap['files'].remove(path)
                if key=='stale':changed['cleanup']['buttons'].append(12016)
                if key=='residue':
                    if name=='reboot':changed['cold']['files'].append(path)
                    else:
                        changed['cleanup']['disk']['files'].append(path)
                        changed['after']['files'].append(path)
            try:check(name,base,changed,text)
            except ValueError:negatives.append(key)
            else:raise ValueError('accepted '+key)
        total+=len(negatives)
        print(name,'rejected mutations',negatives)
    names=set()
    for line in (w/'SHA256SUMS').read_text().splitlines():
        checksum,path=line.split('  ')
        need(sha(w/path)==checksum,'integrity '+path)
        names.add(path)
    for name in trials:
        for filename in ['guest.log','observation.json','review.png','downloads.png']:
            need(name+'/'+filename in names,filename)
        if name=='reboot':need('reboot/cold.log' in names and 'reboot/cold.png' in names and 'reboot/stage.png' in names,'restart proof')
        elif name in staged:need(name+'/cleanup.png' in names and name+'/stage.png' in names,'stage capture')
    for rel in ['base/base.json','base/install.log','base/installed.png','fixtures.py','fixtures.json','media.py','pin.json','base.py','trial.py','run.py','verify.py']:
        need(rel in names,'missing checksum '+rel)
    print('verified',len(names),'checksums, rejected',total,'mutations')
if __name__=='__main__':verify()
