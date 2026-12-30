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
 need(b['build']=='f942320a4a0fd946330e4c924c778949' and 'M7_DESKTOP_READY build='+b['build'] in log and 'M7_WINDOW_OPEN app=0x0000000000000013' in log,'cold boot desktop and Windows Apps')
 need(not any('.iso' in s.lower() or 'blkdebug' in s for s in b['args']) and sum('owned.img' in s for s in b['args'])==1,'media')
 need(b['proof']['logical_bytes']==4294967296 and b['proof']['source_sha256']==b['proof']['clone_sha256']=='fc33c9470f77c6c96ee70e758282007c884182f2154405c5d4406252a677c897' and b['source_still_identical'],'disk clone')
 need(b['path'] is None and len(b['events'])==1 and b['events'][0]['name']=='products','UI state')
 buttons=b['events'][0]['buttons']
 need(12004 in buttons and not any(12200<=k<=12207 or k==12301 for k in buttons),'registered application')
 need(re.findall('M142_CHILD_EXIT pid=0x0*([a-f]) code=0x0*([0-9a-f]+)',events)==[('b','8000ffff'),('c','1'),('a','0')] and re.findall('M8_JOB_FAILED code=0x0*([a-f0-9]+)',events)[-1]=='8000ffff','child and task outcomes')
 lines=[s.split(' bytes=')[0] for s in worker.split('Mapped PE image: ')[1:]]
 need(lines==['default-browser-agent.exe','msvcp140.dll','vcruntime140.dll','vcruntime140_1.dll','firefox.exe','mozglue.dll','msvcp140.dll','vcruntime140.dll','vcruntime140_1.dll'],'mapping order')
 notice='Import diagnostics stopped after 24 unresolved entries; subsequent imports were not checked.'
 chunks=worker.split('Mapped PE image: ')[1:]
 need(worker.count(notice)==0,'Firefox diagnostic cutoff')
 lists=[re.findall('Unsupported import: (.*)',chunk) for chunk in chunks]
 need([len(v) for v in lists]==[0,0,0,0,0,0,0,0,18] and len(set(sum(lists,[])))==18,'unique reported imports')
 def normal(file):
    return [k[7:]+'!'+v for k,items in imp['core/'+file]['imports'].items() if k.startswith('Import ') for v in items]
 parent=normal('msvcp140.dll')
 for index,name,count,indices in [(8,'firefox.exe',325,[266,267,272,274,276,277,279,280,284,287,288,290,292,293,295,299,301,302])]:
    direct=normal(name)
    need(len(direct)==count and [direct[i] for i in indices]==lists[index],'direct import sequence')
    need([n for n in imp if n.startswith('core/') and set(lists[index]).issubset(normal(n[5:]))]==['core/'+name],'unique source among inventoried images')
 deferred=[re.findall('Unavailable on call: (.*)',chunk) for chunk in worker.split('Mapped PE image: ')[1:]]
 need([len(v) for v in deferred]==[0,0,0,9,0,15,0,0,68] and deferred[3]==deferred[8][:9] and len(set(sum(deferred,[])))==75,'deferred calls')
 need([parent[i].lower() for i in [132,133,134,143,159,174,177,181,183]]==[n.lower() for n in deferred[3]],'MSVCP140 deferred entries')
 glue=normal('mozglue.dll')
 need([glue[i].lower() for i in (147,148)]==[n.lower() for n in deferred[8][9:11]],'mozglue extra deferred entries')
 need([glue[i] for i in [12,20,22,23,51,92,93,99,100,101,102,103,104,106,107]]==deferred[5],'mozglue deferred entries')
 firefox=normal('firefox.exe')
 need([firefox[i].lower() for i in [54,55,56,57,59,60,61,62,63,64,66,67,68,69,70,71,72,73,74,75,76,77,80,81,82,83,84,85,86,87,88,89,90,91,92,93,125,134,137,141,145,154,174,175,176,196,216,228,230,233,237,243,244,246,247,249,254]]==[n.lower() for n in deferred[8][11:]],'Firefox deferred entries')
 need(worker.count('Unsupported import: ')==18 and worker.count('Unavailable on call: ')==92,'unexpected extra entry')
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
for i in range(14):
 t=copy.deepcopy(args)
 if i==0:t[1]['proof']['clone_sha256']='bad'
 if i==1:t[1]['events'][0]['buttons'].append(12200)
 if i==2:t[1]['cold']['files'].append('/Applications/Windows/sample/firefox.exe')
 if i==3:t[1]['after']['hashes'].pop('/Users/Owner/Downloads/Firefox Setup 160.0.1.msi')
 if i==4:t[3]=t[3].replace('!_wfullpath','!unknown')
 if i==5:t[4]+=' ERROR_IO_DEVICE 1117'
 if i==6:t[5]=t[5].replace('M142_CHILD_EXIT','missing',1)
 if i==8:t[3]+='Import diagnostics stopped after 24 unresolved entries; subsequent imports were not checked.'
 if i==9:t[3]=t[3].replace('!WaitOnAddress','!unknown')
 if i==10:t[3]=t[3].replace('!CloseThreadpoolWait','!unknown')
 if i==12:t[3]=t[3].replace('!wcstok_s','!unknown')
 if i==13:t[3]=t[3].replace('!IsBadReadPtr','!unknown')
 if i==11:t[1]['after']['files'].append('/Data/Windows/extra')
 if i==7:t[1]['args'].append('other.iso')
 try:verify(*t)
 except ValueError:continue
 raise ValueError('accepted false evidence '+str(i))
print('Negative outcome verified. AMD64 child exits 0x8000ffff and 1. No registered app after cold boot. 94 data files remain. Fourteen mutations rejected.')


