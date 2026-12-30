from pathlib import Path
import copy,re,json,hashlib
w=Path(__file__).parent
def need(b,why):
 if not b:raise ValueError(why)
def read(n):return json.loads((w/(n+'.json')).read_bytes())
r=read('reference')
m=read('registered')
imp=read('imports')
def verify(a,b,orig,worker,log,events):
 need(r['msi']=='6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681' and len(r['items'])==76,'reference')
 need(len(imp)==20 and len(m['data'])==17,'import inventory')
 for n,im in imp.items():
    need(im['sha256']==r['items'][n]['sha256'],'PE origin')
    if im['machine']!='x86_64':continue
    for lib,names in im['imports'].items():
        need(sorted(names)==sorted(n for ary in m['data'][n][lib]['status'].values() for n in ary),'registry inventory')
 need(not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',log+events,re.I),'guest health')
 need(b['build']=='29e5257a5902561b7b96c7852b1084f4' and 'M7_DESKTOP_READY build='+b['build'] in log and 'M7_WINDOW_OPEN app=0x0000000000000013' in log,'cold boot desktop and Windows Apps')
 need(not any('.iso' in s.lower() or 'blkdebug' in s for s in b['args']) and sum('owned.img' in s for s in b['args'])==1,'media')
 need(b['proof']['logical_bytes']==4294967296 and b['proof']['source_sha256']==b['proof']['clone_sha256']=='750b429340824759b2668dbb4fc98b72b755b3f6b9dede11212db92e83e6e582' and b['source_still_identical'],'disk clone')
 need(b['path'] is None and len(b['events'])==1 and b['events'][0]['name']=='products','UI state')
 buttons=b['events'][0]['buttons']
 need(12004 in buttons and not any(12200<=k<=12207 or k==12301 for k in buttons),'registered application')
 for module,count in [('kernel32',454),('ntdll',50)]:
    pe=read(module+'-mapped')
    need(pe['runtime']==m['runtime'] and len(pe['exports'])==count,'embedded runtime PE metadata')
 need(re.findall('M142_CHILD_EXIT pid=0x0*([a-f]) code=0x0*([a-f0-9]+)',events)==[('c','1'),('b','8000ffff'),('d','1'),('a','0')] and re.findall('M8_JOB_FAILED code=0x0*([a-f0-9]+)',events)[-1]=='1','child and task outcomes')
 need(re.findall('W8_PROCESS_CREATE parent=0x0*([0-9a-f]) child=0x0*([a-f]) machine=(\\w+)',events)==[('9','a','i386'),('a','b','amd64'),('b','c','amd64'),('a','d','amd64')],'processes')
 import collections
 observed=collections.Counter((lib,fn,int(err,16)) for lib,fn,err in re.findall(r'PE32_BIND_ERROR library=(\S+) symbol=(\S+) error=0x([0-9a-f]+)',events))
 expect={('WININET.dll','HttpQueryInfoW',126):38,('KERNEL32.dll','SetHandleCount',127):1,('ADVAPI32.dll','LookupAccountNameW',127):1,('ADVAPI32.dll','OpenThreadToken',127):1,('ADVAPI32.dll','SetSecurityDescriptorDacl',127):1,('KERNEL32.dll','HeapSize',127):1}
 need(observed==expect,'bindings')
 first=['default-browser-agent.exe','msvcp140.dll','vcruntime140.dll','kernel32.dll','vcruntime140_1.dll']
 child=['firefox.exe','mozglue.dll','ntdll.dll','msvcp140.dll','vcruntime140.dll','kernel32.dll','vcruntime140_1.dll','nss3.dll']
 chunks=worker.split('Mapped PE image: ')[1:]
 need([s.split(' bytes=')[0] for s in chunks]==first+child*2,'mapping order')
 nss=read('nss')
 need(nss['sha256']==r['items']['core/nss3.dll']['sha256'] and len(nss['ordinals'])==30,'original NSS')
 missing=['WSOCK32.dll!'+str(i) for i in nss['ordinals'][:24]]
 notice='Import diagnostics stopped after 24 unresolved entries; subsequent imports were not checked.'
 need(worker.count(notice)==2 and worker.count('Unsupported import: ')==48,'truncation')
 for idx in [12,20]:
    need(re.findall('Unsupported import: (.*)',chunks[idx])==missing and notice in chunks[idx],'first 24 in both runs')
 deferred=re.findall('Unavailable on call: (.*)',worker)
 need(hashlib.sha256(worker.encode()).hexdigest()=='c71d42bfb1e5424270cbc465446fef27f071bf75422b34041fbe07d78f068936','full worker text')
 need(len(deferred)==168 and len(set(deferred))==68 and deferred[18:93]==deferred[93:],'unavailable entries')
 need(worker.count('Unavailable provider export: user32.dll!SetProcessDpiAwarenessContext')==2,'provider')
 need('M7_DESKTOP_READY build='+b['build'] in events,'setup build')
 base=set(a['files'])
 for snap,generation,delta in ((orig,1821,99),(b['cold'],1822,98),(b['after'],1822,98)):
    files=set(snap['files'])
    need(snap['generation']==generation and files>=base and len(files-base)==delta,'V6 generation and entries')
    need(not any(n.lower().endswith(('/firefox.exe','/xul.dll','/product.bin')) or n.lower().startswith('/applications/windows/') for n in files),'product not absent')
    need(snap['hashes']==orig['hashes'] and snap['hashes']['/System/Windows/runtime8.elf']['sha256']==m['runtime'],'runtime and persistent files')
    need(snap['hashes']['/Users/Owner/Downloads/Firefox Setup 160.0.1.msi']['sha256']==r['msi'],'original MSI')
    need(not ({v['sha256'] for v in snap['hashes'].values()} & {j['sha256'] for j in r['items'].values()}),'archive content remained')
    left={k:v for k,v in snap['hashes'].items() if k not in base}
    need(len(left)==94 and sum(v['size']==552 and '/Files/m' in k for k,v in left.items())==93 and sum(v['size'] for v in left.values())==51344,'remaining files')
    need(left['/Data/Windows/InstallGenerations/{1294A4C5-9977-480F-9497-C0EA1E630130}']['sha256']==hashlib.sha256((1).to_bytes(8,'little')).hexdigest(),'generation record')
 need(set(orig['files'])-set(b['cold']['files'])=={'/Data/Windows/InstallerStage'},'stage directory')
args=[read('before'),read('observation'),read('original'),(w/'worker.log').read_text(),(w/'guest.log').read_text(),(w/'setup-events.log').read_text()]
verify(*args)
for i in range(14):
 t=copy.deepcopy(args)
 if i==0:t[1]['proof']['clone_sha256']='bad'
 if i==1:t[1]['events'][0]['buttons'].append(12200)
 if i==2:t[1]['cold']['files'].append('/Applications/Windows/sample/firefox.exe')
 if i==3:t[1]['after']['hashes'].pop('/Users/Owner/Downloads/Firefox Setup 160.0.1.msi')
 if i==4:t[3]=t[3].replace('!116','!unknown')
 if i==5:t[4]+=' ERROR_IO_DEVICE 1117'
 if i==6:t[5]=t[5].replace('M142_CHILD_EXIT','missing',1)
 if i==8:t[3]+='Import diagnostics stopped after 24 unresolved entries; subsequent imports were not checked.'
 if i==9:t[3]=t[3].replace('!RtlUnwind','!unknown')
 if i==10:t[5]=t[5].replace('HeapSize','Unknown')
 if i==12:t[3]=t[3].replace('!SetProcessDpiAwarenessContext','!unknown')
 if i==13:t[5]=t[5].replace('HttpQueryInfoW','Wrong',1)
 if i==11:t[1]['after']['files'].append('/Data/Windows/extra')
 if i==7:t[1]['args'].append('other.iso')
 try:verify(*t)
 except ValueError:continue
 raise ValueError('accepted false evidence '+str(i))
print('Negative outcome verified. Two AMD64 children exited 1. No registered app after cold boot. 94 data files remain. Fourteen mutations rejected.')



