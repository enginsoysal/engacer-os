from pathlib import Path
import copy,hashlib,json,re
w=Path(__file__).resolve().parent
def read(n):return json.loads((w/n).read_text(encoding="utf-8-sig"))
def need(cond,msg):
    if not cond:raise ValueError(msg)
def healthy(log):
    need(not re.search(r"QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b",log,re.I),"health")
def present(disk,path,digest):
    need(path in disk['files'] and disk['hashes'].get(path,{}).get('sha256')==digest,'missing/changed '+path)
stamp=read('native.json')
base=read('base.json')
refs=read('reference.json')
def verify(short,x,ref,log):
    vendor=read(short+'-vendor.json')
    cert=read(short+'-check.json')
    need(cert['status']=='Valid' and cert['certificate']==vendor['certificate'] and cert['signer']==vendor['signer'],'certificate')
    need(x['sha256']==cert['sha256']==vendor['sha256']==ref['msi'] and cert['sha512']==vendor['line'].split()[0],'input')
    need(x['bytes']==ref['bytes']==cert['bytes'] and x['target']=='/Users/Owner/Downloads/'+ref['filename'],'target')
    need(x['build']==stamp['build'] and 'ENGINE_OS_KERNEL_ENTRY build='+stamp['build'] in log,'build')
    need(x['runtime']==stamp['runtime'] and len(x['runtime'])==3,'runtime')
    need(x['proof']['source_sha256']==x['proof']['clone_sha256']==base['disk'],'clone')
    need(ref['kind']==3074 and ref['key']=='WrappedExe' and ref['machine']=='i386','helper')
    sec=ref['sections']
    need(all(row['WX']==((int(row['flags'],16)&0xa0000000)==0xa0000000) for row in sec),'flags')
    mixed=sum(row['WX'] for row in sec)
    first=min(row['rawOffset'] for row in sec if row['rawBytes'])
    need(len(sec)==3 and mixed==2 and ref['tableEnd']<=first<=ref['headers'],'raw PE')
    need((first<ref['headers'])==(short=='thunderbird'),'header discrepancy')
    healthy(log)
    healthy(x['worker'])
    need(stamp['source']=='a3fc7ac30f8f8bb72fcbbf10ef1a2dd39ed13fdf' and all(f.startswith(('tests/m14/','evidence/x36-investigation/spawn-native/before/','evidence/x36-investigation/spawn-native/before2/')) for f in stamp['auxiliary_diff']),'source')
    need(x['review']['buttons'].count(12015)==1 and 12017 not in x['review']['buttons'],'review stage only')
    need(x['stage']['buttons'].count(12017)==1 and 12016 in x['stage']['buttons'],'Run after staging')
    phases=['review','stage']
    for phase in phases:
        r=x[phase]
        healthy(r['app']['notice'])
    for disk in [x['before']]+[x[p]['disk'] for p in phases]:
        present(disk,x['target'],ref['msi'])
        for path,sha in stamp['runtime'].items():present(disk,path,sha)
        staged=[row for k,row in disk['hashes'].items() if '/InstallerStage/' in k]
        if disk is x['stage']['disk']:
            need(len(staged)==1 and staged[0]['sha256']==ref['stream'] and staged[0]['size']==ref['streamBytes'] and staged[0]['exactPayload'],'payload')
        else:need(not staged,'stage timing')
    literal=f"PE32 layout sections={len(sec)} mixed={mixed} image-bytes={ref['image']}"
    need(x['worker'].splitlines().count(literal)==1,'layout')
    prior=read('prior.json')
    need(all(prior[k]==stamp[k] for k in ('source','build','runtime','files','esp_trimmed')),'build difference')
    need('post' not in x and 'after' not in x,'no completed run')
    run=x['attempt']
    need(x['filter']==hex(ref['base']+ref['entry'])+'+1','filter')
    need(run['command']==run['control'][-1]==12017 and run['controlPolls']>=1,'control')
    need(run['checks']==0 and run['samples']==[],'no live sample')
    need(x['cpu']=={'bytes':0,'input_sha256':hashlib.sha256(b'').hexdigest(),'records':[]},'no filtered entry')
    need(log.count(run['prefixEnd'])==1,'unique Run dispatch prefix')
    tail=log.split(run['prefixEnd'])[1]
    panic='KERNEL_PANIC exception=0x0000000000000008 error=0x0000000000000000 rip=0x0000000000218e36 cr2=0xffff800000000ff8'
    need(tail.splitlines()==[panic,'OWN_IDT_EXCEPTION_HANDLED'] and log.count('KERNEL_PANIC')==1,'reproduced kernel panic')
    need(not any(k in log for k in ['PE32_APP path=','PE32_CALL36','PE32_SEAL36','PE32_MISSING_EXPORT']),'unexpected helper evidence')
    err=(w/(short+'-failure.txt')).read_text()
    need('Run staged helper requested\nConnectionResetError: [WinError 10054]' in err,'QMP loss')
irq=read('irq.json')
need(irq['symbol'].split()[0]=='218e00' and irq['symbol'].endswith(' block_irq') and irq['instruction'].split()==['218e36:','53','pushq','%rbx'],'IRQ observation')
for short in ['firefox','thunderbird']:
    key='fdv'+short
    x=read(key+'/observation.json')
    x['cpu']=read(key+'/cpu.json')
    ref=refs['seal'+short]
    log=(w/key/'guest.log').read_text()
    verify(short,x,ref,log)
    print(short,'FAILURE REPRODUCED: kernel double fault after Run, no observed helper entry, no 1117 signature')
    for fault in ['input','worker','run','control','1117','stage','stream','panic','vector','rip','cr2','missing','entry','cpu','completed']:
        y=copy.deepcopy(x)
        s=log
        if fault=='input':y['sha256']='bad'
        if fault=='worker':y['worker']=''
        if fault=='run':y['attempt']['command']=0
        if fault=='control':y['attempt']['control'][-1]=0
        if fault=='1117':s+='\ncode=1117\n'
        if fault=='stage':y['stage']['buttons']=[]
        if fault=='stream':
            for n,row in y['stage']['disk']['hashes'].items():
                if '/InstallerStage/' in n:row['exactPayload']=False
        if fault=='panic':s=s.replace('KERNEL_PANIC','success')
        if fault=='vector':s=s.replace('exception=0x0000000000000008','exception=0x0000000000000000')
        if fault=='rip':s=s.replace('218e36','218e37')
        if fault=='cr2':s=s.replace('00000ff8','00000ff7')
        if fault=='missing':s+='PE32_MISSING_EXPORT'
        if fault=='entry':s+='PE32_APP path=test'
        if fault=='cpu':y['cpu']['records'].append({})
        if fault=='completed':y['post']={}
        try:verify(short,y,ref,s)
        except ValueError:print('rejected altered',fault)
        else:raise ValueError('accepted alteration '+fault)
