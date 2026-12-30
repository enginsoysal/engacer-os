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
 need(b['build']=='f942fddd4d9f351c1d1e4cfb4c576be1' and 'M7_DESKTOP_READY build='+b['build'] in log and 'M7_WINDOW_OPEN app=0x0000000000000013' in log,'cold boot desktop and Windows Apps')
 need(not any('.iso' in s.lower() or 'blkdebug' in s for s in b['args']) and sum('owned.img' in s for s in b['args'])==1,'media')
 need(b['proof']['logical_bytes']==4294967296 and b['proof']['source_sha256']==b['proof']['clone_sha256']=='7d2f6d40ef9f21a9847002c389ebb8dcbd7e699aaf2a4e1f1d2d6a8bc714bf16' and b['source_still_identical'],'disk clone')
 need(b['path'] is None and len(b['events'])==1 and b['events'][0]['name']=='products','UI state')
 buttons=b['events'][0]['buttons']
 need(12004 in buttons and not any(12200<=k<=12207 or k==12301 for k in buttons),'registered application')
 need(re.findall('M142_CHILD_EXIT pid=0x0*([a-f]) code=0x0*([0-9])',events)==[('b','1'),('c','1'),('a','0')] and re.findall('M8_JOB_FAILED code=0x0*([a-f0-9]+)',events)[-1]=='1','child and task outcomes')
 lines=[s.split(' bytes=')[0] for s in worker.split('Mapped PE image: ')[1:]]
 need(lines==['default-browser-agent.exe','msvcp140.dll','vcruntime140.dll','vcruntime140_1.dll','firefox.exe','mozglue.dll','msvcp140.dll','vcruntime140.dll','vcruntime140_1.dll'],'mapping order')
 notice='Import diagnostics stopped after 24 unresolved entries; subsequent imports were not checked.'
 need('diagnostics stopped' not in worker.lower() and 'truncat' not in worker.lower(),'unexpected truncation')
 lists=[re.findall('Unsupported import: (.*)',chunk) for chunk in worker.split('Mapped PE image: ')[1:]]
 need([len(v) for v in lists]==[0,0,0,20,0,0,0,0,20] and lists[3]==lists[-1],'two matching reported lists')
 missing=lists[3]
 need(len(set(missing))==20 and sum(x.split('!')[1] in m['byName'] for x in missing)==1,'unique unresolved and same-name registrations')
 def normal(file):
    return [k[7:]+'!'+v for k,items in imp['core/'+file]['imports'].items() if k.startswith('Import ') for v in items]
 parent=normal('msvcp140.dll')
 need(len(parent)==185 and [parent[i] for i in [31,64,71,73,85,86,87,88,89,90,91,92,97,98,99,105,106,107,108,109]]==missing,'direct import sequence')
 need(not set(missing).intersection(normal('vcruntime140_1.dll')),'last mapped image is not the importer')
 need([n for n in imp if n.startswith('core/') and set(missing).issubset(normal(n[5:]))]==['core/msvcp140.dll'],'unique source among inventoried images')
 deferred=[re.findall('Unavailable on call: (.*)',chunk) for chunk in worker.split('Mapped PE image: ')[1:]]
 need([len(v) for v in deferred]==[0,0,0,9,0,15,0,0,9] and deferred[3]==deferred[8] and len(set(sum(deferred,[])))==24,'deferred calls')
 need([parent[i].lower() for i in [132,133,134,143,159,174,177,181,183]]==[n.lower() for n in deferred[3]],'MSVCP140 deferred entries')
 glue=normal('mozglue.dll')
 need([glue[i] for i in [12,20,22,23,51,92,93,99,100,101,102,103,104,106,107]]==deferred[5],'mozglue deferred entries')
 need(worker.count('Unsupported import: ')==40 and worker.count('Unavailable on call: ')==33,'unexpected extra entry')
 need('M7_DESKTOP_READY build='+b['build'] in events,'setup build')
 base=set(a['files'])
 for snap,generation,delta in ((orig,1805,99),(b['cold'],1806,98),(b['after'],1806,98)):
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
for i in range(12):
 t=copy.deepcopy(args)
 if i==0:t[1]['proof']['clone_sha256']='bad'
 if i==1:t[1]['events'][0]['buttons'].append(12200)
 if i==2:t[1]['cold']['files'].append('/Applications/Windows/sample/firefox.exe')
 if i==3:t[1]['after']['hashes'].pop('/Users/Owner/Downloads/Firefox Setup 160.0.1.msi')
 if i==4:t[3]=t[3].replace('!_seh_filter_dll','!unknown')
 if i==5:t[4]+=' ERROR_IO_DEVICE 1117'
 if i==6:t[5]=t[5].replace('M142_CHILD_EXIT','missing',1)
 if i==8:t[3]+='Import diagnostics stopped after 24 unresolved entries; subsequent imports were not checked.'
 if i==9:t[3]=t[3].replace('!WaitOnAddress','!unknown')
 if i==10:t[3]=t[3].replace('!CloseThreadpoolWait','!unknown')
 if i==11:t[1]['after']['files'].append('/Data/Windows/extra')
 if i==7:t[1]['args'].append('other.iso')
 try:verify(*t)
 except ValueError:continue
 raise ValueError('accepted false evidence '+str(i))
print('Negative outcome verified. Two AMD64 children exited 1. No registered app after cold boot. 94 data files remain. Twelve mutations rejected.')


