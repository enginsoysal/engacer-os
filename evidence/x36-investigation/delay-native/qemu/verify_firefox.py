"""Independent native Firefox staging checks. Run without external packages."""
from pathlib import Path
import copy,hashlib,json,re,struct,subprocess,sys
w=Path(__file__).resolve().parent
def read(n):return json.loads((w/n).read_text(encoding="utf-8-sig"))
def text(n):return (w/n).read_text(encoding='utf8')
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
def num(x):return f'0x{x:016x}'
pin=read('native.json')
d=read('delayok/observation.json')
def healthy(log):
    need("ENGINE_OS_KERNEL_ENTRY build="+pin["build"] in log,"boot")
    need(not re.search(r"KERNEL_PANIC|QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE|\b1117\b|M8_PROCESS_FAULT",log,re.I),"health")
def present(disk,path,digest):
    need(path in disk['files'] and disk['hashes'].get(path,{}).get('sha256')==digest,'missing/changed '+path)

x=read('delayfirefox/observation.json')
ref=read('reference.json')
pe=read('pe.json')
stamp=read('native.json')
need(stamp['source']=='f0b0be77d1ffe265d230abc886f19927df2e508b','source')
need(d['build']==x['build']==stamp['build'],'different builds')
need(x['runtime']==d['runtime']==stamp['runtime'] and len(x['runtime'])==3,'runtime')
for z in [x,d]:
    need(z['proof']['source_sha256']==z['proof']['clone_sha256']==read('base.json')['disk'],'clone')
    for path,sha256 in x['runtime'].items():
        present(z['before'],path,sha256)
        present(z['after'] if 'after' in z else z['boot1-end'],path,sha256)
need(x['sha256']==pe['msi']==ref['msi'] and pe['payload']==ref['stream'],'input')
need(pe['machine']=='i386' and any(r['WX'] for r in pe['sections']),'helper')
log=text('delayfirefox/guest.log')
healthy(log)
need(not re.search('PE32_APP path=|Installer.exe|M8_PROCESS_FAULT',log),'unexpected process')
need(12015 in x['review']['buttons'] and 12016 in x['stage']['buttons'],'stage controls')
need('cannot run natively' in x['stage']['app']['notice'],'native refusal')
for phase in ['review','stage','cleanup']:
    r=x[phase]
    need(not {12003,12017}.intersection(r['buttons']),'run or confirm')
    need('1117' not in r['app']['notice'],'storage')
for disk in [x['before'],x['review']['disk'],x['stage']['disk'],x['cleanup']['disk'],x['after']]:
    present(disk,x['target'],ref['msi'])
    need(not any(k.startswith('/Applications/Windows/') for k in disk['files']),'unexpected product')
    staged=[row for k,row in disk['hashes'].items() if '/InstallerStage/' in k]
    if disk is x['stage']['disk']:
        need(len(staged)==1 and staged[0]['sha256']==ref['stream'] and staged[0]['size']==ref['streamBytes'] and staged[0]['exactPayload'],'payload')
    else:need(not staged,'stage timing')
need(not x['installed'],'registered')
print('Firefox MSI reached native refusal. No installation. No 1117 signature in the Firefox boot log.')

need(log.count("M8_CPL3_CREATED command=")==1 and "M8_JOB_FAILED code=0x0000000000000032" in log,"review job status")
need('cannot run this helper' in x['worker'] and 'writable executable code' in x['worker'],'review reason')
need(x['after']['hashes']['/Data/Windows/InstallGenerations/'+ref['product']]['generation']==1,'generation')
need(not x['removed'],'unexpected removal')

