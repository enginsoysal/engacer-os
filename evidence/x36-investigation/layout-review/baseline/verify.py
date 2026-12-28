from pathlib import Path
import copy,hashlib,json,re
w=Path(__file__).resolve().parent
def read(n):return json.loads((w/n).read_text(encoding="utf-8-sig"))
def need(cond,msg):
    if not cond:raise ValueError(msg)
def healthy(log):
    need(not re.search(r"KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b|M8_PROCESS_FAULT",log,re.I),"health")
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
    need(not re.search('PE32_APP path=|Installer.exe|M8_PROCESS_FAULT',log),'unexpected process')
    need(log.count("M8_CPL3_CREATED command=")==1 and ("M8_JOB_FAILED code=0x000000000000000d" if short=="thunderbird" else "M8_JOB_FAILED code=0x0000000000000032") in log,"review job status")
    blocked=stamp['source']=='c4b9ddf4e5bc1f2a46239821ee0ddda0ed2e872f' and short=='thunderbird'
    if blocked:
        need('PE32 layout invalid or unsupported' in x['worker'],'expected first build regression')
        need('stage' not in x and 12015 not in x['review']['buttons'],'unexpected stage')
    else:
        literal=f"PE32 layout sections={len(sec)} mixed={mixed} image-bytes={ref['image']}"
        need(x['worker'].splitlines().count(literal)==1,'layout')
        need(12015 in x['review']['buttons'] and 12016 in x['stage']['buttons'],'stage controls')
        need('cannot run natively' in x['stage']['app']['notice'],'native refusal')
        need('cannot run this helper' in x['worker'] and 'writable executable code' in x['worker'],'review reason')
        need(x['after']['hashes']['/Data/Windows/InstallGenerations/'+ref['product']]['generation']==1,'generation')
    phases=['review'] if blocked else ['review','stage','cleanup']
    for phase in phases:
        r=x[phase]
        need(not {12003,12017}.intersection(r['buttons']),'run or confirm')
        healthy(r['app']['notice'])
    for disk in [x['before']]+[x[p]['disk'] for p in phases]+[x['after']]:
        present(disk,x['target'],ref['msi'])
        for path,sha in stamp['runtime'].items():present(disk,path,sha)
        need(not any(k.startswith('/Applications/Windows/') for k in disk['files']),'unexpected product')
        staged=[row for k,row in disk['hashes'].items() if '/InstallerStage/' in k]
        if not blocked and disk is x['stage']['disk']:
            need(len(staged)==1 and staged[0]['sha256']==ref['stream'] and staged[0]['size']==ref['streamBytes'] and staged[0]['exactPayload'],'payload')
        else:need(not staged,'stage timing')
    need(not x['installed'] and not x['removed'],'registration or removal')
    return 'review classification failed, no staging available' if blocked else 'layout matched, stage/remove only'
for short in ['firefox','thunderbird']:
    key='layout'+short
    x=read(key+'/observation.json')
    ref=refs[key]
    log=(w/key/'guest.log').read_text(encoding='utf8')
    print(short,verify(short,x,ref,log))
    for fault in ['worker','input','run','1117','flags']+(['stream'] if 'stage' in x else []):
        y,r,s=copy.deepcopy((x,ref,log))
        if fault=='worker':y['worker']=''
        if fault=='input':y['sha256']='0'*64
        if fault=='run':y['review']['buttons'].append(12017)
        if fault=='1117':s+='\ncode=1117\n'
        if fault=='flags':r['sections'][0]['flags']='0x40000000'
        if fault=='stream':r['stream']='0'*64
        try:verify(short,y,r,s)
        except ValueError as e:print('rejected altered',fault,str(e))
        else:raise ValueError('missed '+fault)


