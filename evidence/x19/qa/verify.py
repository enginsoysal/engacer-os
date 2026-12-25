"""Cross-check X19 measurements without launching QEMU or relying on the OS summary."""
from pathlib import Path
import copy,hashlib,json,re
w=Path(__file__).resolve().parent
def read(p):return json.loads((w/p).read_bytes())
def sha(f):
    with f.open('rb') as fp:return hashlib.file_digest(fp,'sha256').hexdigest()
def need(x,message):
    if not x:raise ValueError(message)
def text(p):return (w/p).read_text(encoding='utf8')
pin=read('pin.json')
cases=read('fixtures.json')
trials=['success','exit7','interrupt','mismatch','second','elevated','plain','deny']
target='/Users/Owner/Downloads/input.msi'
prefix='/Applications/Windows/'
gp='/Data/Windows/InstallGenerations'
welcome='/System/Settings/firstboot11-Owner.bin'
def check_fixtures():
    need(set(cases)==set(trials),'fixture set')
    for key in ['sha256','input','product','action','source']:
        need(len(set(c[key] for c in cases.values()))==len(cases),'distinct '+key)
    for name,c in cases.items():
        need(c['payload']!=c['helper'],'payload is helper')
        need(c['mode']=={'exit7':'7','interrupt':'w'}.get(name,'0'),'mode')
        need(c['type']==dict(elevated=3074,plain=None).get(name,1026),'type')
        need(re.fullmatch('[a-f0-9]{24,86}',c['input']),'input')
        expected=''.join('0123456789abcdef'[(int(v,16)+i*5+3)&15] for i,v in enumerate(c['input'][::-1]))
        if name=='deny':expected='5/5'
        need(expected==c['output'] and c['digest']==hashlib.sha256(expected.encode()).hexdigest(),'stdout oracle')
        need((c['claim']==c['digest'])==(name!='mismatch'),'declared digest')
def log_ok(log):
    need('ENGINE_OS_KERNEL_ENTRY build='+pin['build'] in log,'build')
    need(not re.search(r'QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE|\b1117\b',log,re.I),'storage')
def check_base(base,log):
    log_ok(log)
    need('M6_INSTALL_PASS' in log,'OS installation')
    need(base['empty']=='a7c744c13cc101ed66c29f672f92455547889cc586ce6d44fe76ae824958ea51','empty disk')
    need(base['iso']==pin['iso'] and base['build']==pin['build'],'base')
    need(not any(k.lower().startswith(('/applications/windows/','/data/windows/')) or k.lower().endswith('.msi') for k in base['files']),'preinstalled')
def check(name,base,d,log,cold):
    log_ok(log)
    need('M7_DESKTOP_READY build='+pin['build'] in log,'boot')
    need(d['iso']==pin['iso'] and d['build']==pin['build'],'media')
    need(d['proof']['source_sha256']==d['proof']['clone_sha256']==base['disk'],'clone')
    c=cases[name]
    need(d['sha256']==c['sha256'] and d['bytes']==c['bytes'],'MSI input')
    review=d['review']
    need(d['target']==review['app']['path']==target,'source path')
    before=d['before']
    need(sorted(base['files']+[target])==before['files'],'extra input')
    need(before['hashes'][target]==dict(sha256=c['sha256'],size=c['bytes']),'disk source')
    need(review['disk']['files']==before['files'],'review mutation')
    first=before['hashes']
    known=review['disk']['hashes']
    need(first.keys()==known.keys() and sorted(k for k in first if first[k]!=known[k])==[welcome],'unrelated writes')
    need(review['buttons'].count(12003)==int(name!='elevated') and 12001 not in review['buttons'],'confirmation')
    need('Mapped Engacer service image: msi.dll' in review['worker'],'review worker')
    app=prefix+c['product']
    stage=app+'/.EngacerMSI'
    gen=gp+'/'+c['product']
    def snapshot(row,added,extra):
        need(sorted(before['files']+added)==row['files'],'exact tree')
        need(set(row['hashes'])==set(known)|set(extra),'exact files')
        need(all(row['hashes'][k]==v for k,v in known.items()),'unrelated change')
    started='MSI_CHILD_STARTED pid='
    finished='MSI_CHILD_FINISHED code='
    if name=='elevated':
        need(not any(x in log for x in (started,finished,'M142_CHILD_EXIT')),'elevated launch')
        need(12015 in review['buttons'] and 'Stage only' in review['app']['notice'],'stage-only offer')
        need('M8_JOB_FAILED code=0x0000000000000032' in log and log.count('M8_CPL3_CREATED')==1,'unsupported review')
        need('sequence=4201 action='+c['action'] in review['worker'],'wrong action')
        need(d['after']==review['disk'],'elevated install')
        return
    need('M147_NATIVE_MSI_READ_ONLY_PLAN_PASS' in review['worker'],'review success')
    dirs=['/Data/Windows',gp,gen]
    payload=[app,stage,stage+'/source.msi',stage+'/stage',app+'/signal.exe']
    if name=='interrupt':
        log_ok(cold)
        cut=d['cut']['disk']
        need(c['output'] in d['cut']['worker'],'cut before output')
        need(log.count(started)==1 and finished not in log and 'M142_CHILD_EXIT' not in log and 'M8_JOB_' not in log.split(started)[1],'cut after exit')
        need(d['after']==cut and d['cold']['disk']==cut,'changed after interruption')
        need(d['cold_proof']['source_sha256']==d['cold_proof']['clone_sha256']==d['interrupted_sha256'],'cold clone')
        snapshot(cut,dirs+payload+[stage+'/transaction.bin',stage+'/stage/action.exe'],[gen,stage+'/source.msi',app+'/signal.exe',stage+'/transaction.bin',stage+'/stage/action.exe'])
        need(cut['hashes'][gen]['counter']==1 and cut['hashes'][stage+'/source.msi']==first[target] and cut['hashes'][app+'/signal.exe']['sha256']==c['payload'],'crash state')
        need(cut['hashes'][stage+'/transaction.bin']['size']>0,'empty transaction')
        need(re.search(r'M142_CHILD_CREATED command=0x0*3 pid=(0x[0-9a-f]+).*MSI_CHILD_STARTED pid=\1',log,re.S),'missing interrupted process')
        need(cut['hashes'][stage+'/stage/action.exe']['sha256']==c['helper'],'wrong helper')
        need(stage+'/transaction.bin' in cut['files'] and app+'/product.bin' not in cut['files'],'journal')
        need(12002 in d['selected']['buttons'] and 12003 in d['confirm']['buttons'] and 12003 in d['retry']['buttons'],'recovery UI')
        dirs.append('/Data/Windows/Transactions')
        snapshot(d['recovered']['disk'],dirs,[gen])
        log=cold
    end=d['end']
    state=end['disk']
    if name not in ('exit7','mismatch'):need(state==d['final' if name=='interrupt' else 'after'],'shutdown disk')
    failed=name in ('exit7','mismatch')
    if name=='plain':
        need(not any(x in log for x in (started,finished,'M142_CHILD_EXIT')),'unexpected helper')
    else:
        code=int(name=='exit7')*7
        need(log.count(started)==log.count(finished)==1,'start/finish count')
        need(c['output'] in end['worker'],'missing child output')
        need('MSI helper exit='+str(code)+' stdout-sha256='+c['digest'] in end['worker'],'exit/digest')
        child=re.findall(r'M142_CHILD_CREATED command=0x0*3 pid=(0x[0-9a-f]+)',log)
        need(len(child)==1 and log.count('M142_CHILD_CREATED')==1,'one child')
        pid=child[0]
        events=['M142_CHILD_CREATED',started+pid,'M142_CHILD_EXIT pid='+pid+' code=0x%016x'%code,finished+'0x%016x'%code]
        need(all(log.count(t)==1 for t in events) and [log.index(t) for t in events]==sorted(log.index(t) for t in events),'child lifetime')
    commands=[int(n,16) for n in re.findall(r'M8_CPL3_CREATED command=(0x[0-9a-f]+)',log)]
    need(commands==([4,1,2] if name=='interrupt' else [1,2,4] if failed else [1,2]),'operation sequence')
    root=re.findall(r'M8_CPL3_CREATED command=0x0*2 pid=(0x[0-9a-f]+)',log)
    need(len(root)==1,'one install attempt')
    status=dict(exit7=1603,mismatch=13).get(name,0)
    root_exit='M142_ROOT_EXIT pid='+root[0]+' code=0x%016x'%status
    marker='M8_JOB_'+('FAILED' if failed else 'DONE')+' code=0x%016x'%status
    need(root_exit in log and marker in log[log.index(root_exit):],'install outcome')
    if name!='plain':need(pid!=root[0] and log.index(finished)<log.index(root_exit),'parent order')
    if failed:
        snapshot(state,dirs+payload+[stage+'/transaction.bin'],[gen,stage+'/source.msi',app+'/signal.exe',stage+'/transaction.bin'])
        need(state['hashes'][stage+'/source.msi']==first[target] and state['hashes'][app+'/signal.exe']['sha256']==c['payload'],'failed transaction sources')
        need(state['hashes'][stage+'/transaction.bin']['size']>0,'empty failed transaction')
        need(12002 in end['buttons'] and 12003 in d['confirm']['buttons'],'manual recovery')
        need(d['recovered']['disk']==d['after'],'changed after recovery')
        snapshot(d['after'],dirs+['/Data/Windows/Transactions'],[gen])
        need('M8_JOB_DONE code=0x0000000000000000' in log.split(marker)[1],'recovery exit')
    if not failed:
        snapshot(state,dirs+payload+[app+'/product.bin'],[gen,stage+'/source.msi',app+'/signal.exe',app+'/product.bin'])
        need(state['hashes'][app+'/signal.exe']['sha256']==c['payload'],'payload')
        need(state['hashes'][stage+'/source.msi']==first[target],'cache')
        need(state['hashes'][app+'/product.bin']['size']>0,'registration')
        need(state['hashes'][gen]['counter']==(2 if name=='interrupt' else 1),'generation')
def verify():
    check_fixtures()
    unit=read('sidecar.json')
    need(unit['commit']==pin['commit'],'sidecar source')
    need(unit['expected']==unit['observed']['repo']==[-2,-5,-2,999,999,999,-2],'sidecar guard')
    need(unit['observed']['always_missing']==[-2,-2,-2,999,999,999,-2] and unit['observed']['always_denied']==[-5,-5,-5,999,999,999,-5],'sidecar controls')
    base=read('base/base.json')
    install=text('base/install.log')
    check_base(base,install)
    for mutation in [install.replace('M6_INSTALL_PASS',''),install+'\nerror=1117\n']:
        try:check_base(base,mutation)
        except ValueError:pass
        else:raise ValueError('invalid base accepted')
    total=2
    for name in trials:
        d=read(name+'/observation.json')
        log=text(name+'/guest.log')
        cold=text(name+'/cold.log') if name=='interrupt' else ''
        check(name,base,d,log,cold)
        tests=['clone','media','input','quarantine','1117','45d','review','confirmation','residue']
        if name=='elevated':tests+=['offer','unsupported']
        if name in ('elevated','plain'):tests+=['launch']
        else:tests+=['noChild','digest','output','exit','pid','supervisor']
        if name not in ('elevated','exit7','mismatch'):tests+=['payload','cache','registration','generation']
        if name=='interrupt':tests+=['cut','beforeWrite','unchanged','cold','interrupted','recovered','retry']
        caught=[]
        for key in tests:
            test=copy.deepcopy(d)
            serial=log
            reboot=cold
            app=prefix+cases[name]['product']
            def mutate(row):
                if key=='residue':row['files'].append(app+'/leftover.exe')
                if key=='payload':row['hashes'][app+'/signal.exe']['sha256']='0'*64
                if key=='cache':row['hashes'][app+'/.EngacerMSI/source.msi']['sha256']='0'*64
                if key=='registration':row['hashes'][app+'/product.bin']['size']=0
                if key=='generation':row['hashes'][gp+'/'+cases[name]['product']]['counter']=0
            if key=='clone':test['proof']['source_sha256']='0'*64
            elif key=='media':test['iso']='0'*64
            elif key=='input':test['before']['hashes'][target]['sha256']='0'*64
            elif key=='quarantine':serial+='\nQUARANTINED\n'
            elif key=='1117':serial+='\nError 1117\n'
            elif key=='45d':serial+='\nstatus=0x0000045d\n'
            elif key=='review':test['review']['disk']['files'].append(app+'/fake.tmp')
            elif key=='confirmation':test['review']['buttons'].append(12003)
            elif key=='offer':test['review']['buttons'].remove(12015)
            elif key=='unsupported':serial=serial.replace('M8_JOB_FAILED','M8_JOB_DONE')
            elif key=='launch':serial+='\nMSI_CHILD_STARTED pid=0x1\n'
            elif key in ('pid','supervisor'):
                token='M142_CHILD_EXIT pid=' if key=='pid' else 'M142_ROOT_EXIT pid='
                serial=serial.replace(token,'missing')
                reboot=reboot.replace(token,'missing')
            elif key=='noChild':
                serial=serial.replace('MSI_CHILD_STARTED','missing')
                reboot=reboot.replace('MSI_CHILD_STARTED','missing')
            elif key in ('digest','output','exit'):
                value={'digest':cases[name]['digest'],'output':cases[name]['output'],'exit':'MSI helper exit='}[key]
                test['end']['worker']=test['end']['worker'].replace(value,'removed')
            elif key=='cut':serial+='\nMSI_CHILD_FINISHED code=0x0\n'
            elif key=='beforeWrite':test['cut']['worker']=''
            elif key=='unchanged':test['cold']['disk']['files'].append(app+'/extra')
            elif key=='cold':test['cold_proof']['clone_sha256']='0'*64
            elif key=='interrupted':
                for row in [test['cut']['disk'],test['after'],test['cold']['disk']]:
                    row['hashes'][app+'/.EngacerMSI/stage/action.exe']['sha256']='0'*64
            elif key=='recovered':test['recovered']['disk']['files'].append(app+'/leftover')
            elif key=='retry':test['retry']['buttons']=[]
            else:
                mutate(test['final' if name=='interrupt' else 'after'])
                if name!='elevated':mutate(test['end']['disk'])
            try:check(name,base,test,serial,reboot)
            except ValueError:caught.append(key)
            else:raise ValueError(name+' accepted '+key)
        total+=len(caught)
        print(name,'rejected mutations',caught)
    names=set()
    for line in text('SHA256SUMS').splitlines():
        checksum,path=line.split('  ')
        need((w/path).resolve().is_relative_to(w) and path not in names and sha(w/path)==checksum,'integrity '+path)
        names.add(path)
    for name in trials:
        for filename in ['guest.log','observation.json','review.png','downloads.png']+(['end.png'] if name!='elevated' else []):
            need(name+'/'+filename in names,filename)
    for rel in ['base/base.json','base/install.log','base/installed.png','fixtures.py','fixtures.json','media.py','pin.json','base.py','trial.py','run.py','verify.py','sidecar.py','sidecar.json','helper.c','deny.c','app.c','permissions.py','interrupt/cold.log','interrupt/powercut.png','interrupt/recovered.png','interrupt/retry.png']:
        need(rel in names,'missing checksum '+rel)
    print('verified',len(names),'checksums, rejected',total,'mutations')
if __name__=='__main__':verify()
