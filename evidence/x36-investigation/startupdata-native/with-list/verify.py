from pathlib import Path
import copy,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def need(c,msg):
 if not c:raise ValueError(msg)
x=read('observation.json')
t=(w/'boot1.log').read_text()
native=read('native.json')
fixture=read('fixtures.json')['vriqa']
cpu=read('cpu.json')['records']
ref=read('reference.json')
root='/Applications/Windows/'+fixture['product']+'/'
def validate(x,t,cpu):
 need(native['source']=='95f916a600d94415de37db2e0e3d6ef00c705c8a' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in t,'source/guest')
 need(x['runtime']==native['runtime'] and x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk']=='527eeca038fd5679d976ab01d1df9263c3cafee0909e344658bfe65cb81cb2b7','guest provenance')
 need(ref['msi']=='6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681','supplier MSI')
 files={k[5:]:v['sha256'] for k,v in ref['items'].items() if k.count('/')==1 and (k=='core/firefox.exe' or k.lower().endswith('.dll'))}
 need(len(files)==35 and fixture['files']==files,'all original hashes')
 for stage in [x['before'],x['boot1-begin'],x['run']['disk'],x['boot1-end']]:
    need(root+'product.bin' in stage['files'],'QA container')
    for f,d in files.items():need(stage['hashes'][root+f]['sha256']==d,'fixture drift')
 s=x['run']['worker']
 need('PE source path: '+root+'firefox.exe' in s and 'PE source path: '+root+'mozglue.dll' in s,'mapped')
 need(not re.search(r'KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',t+'\n'+s,re.I),'guest health')
 need(cpu and all(z['ip']=='0x11003b9c0' and z['cpl']==3 and 'DPL=3 CS64' in z['cs'] for z in cpu),'CPL3')

 prior=read('prior.json')
 pt=(w/'prior.log').read_text()
 need(hashlib.sha256((w/'prior.json').read_bytes()).hexdigest()=='4ffa15b220271e8036eb674110cade835dbcd677d61abdd37401404b95854592' and hashlib.sha256((w/'prior.log').read_bytes()).hexdigest()=='1b46ee7b857c74010be9e593ee645586002fd3437a74a4a9ff17cd04a8f9d22c','control identity')
 need(prior['build']==x['build']=='29e5257a5902561b7b96c7852b1084f4' and prior['runtime']==x['runtime'] and prior['proof']['clone_sha256']==x['proof']['clone_sha256'],'control build')
 need('M142_ROOT_EXIT pid=0x0000000000000008 code=0x00000000000000ff' in pt and not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',pt,re.I),'prior launch')
 extra=root+'dependentlibs.list'
 expect=ref['items']['core/dependentlibs.list']
 need(expect==dict(size=55,sha256='612e53338b53449be39f2e9086e15edc7bb3e7aa56c9d65a9d53b9eb3c3cc77d'),'supplier item')
 base=prior['before']
 need(extra not in base['files'] and sorted(base['files']+[extra])==x['before']['files'] and base['denied']==x['before']['denied'],'control catalogue')
 need({**base['hashes'],extra:expect}==x['before']['hashes'],'only one new data file')
 for stage in [x['before'],x['boot1-begin'],x['run']['disk'],x['boot1-end']]:
    need(stage['hashes'].get(extra)==expect,'unchanged data')

 need('Mapped PE image: kernel32.dll bytes=49152 source-fnv32=343142428' in s and 'Mapped PE image: ntdll.dll bytes=16384 source-fnv32=4031878450' in s and s.count('Unavailable on call:')==75,'observed imports')
 need('Unavailable provider export: user32.dll!SetProcessDpiAwarenessContext' in s and 'Unavailable provider export: user32.dll!SetProcessDpiAwarenessContext' in prior['run']['worker'],'shared warning')
 need('Mapped PE image: nss3.dll' not in prior['run']['worker'] and 'Mapped PE image: nss3.dll bytes=3072000 source-fnv32=1215413097' in s and 'PE source path: '+root+'nss3.dll' in s,'new load stage')
 ids=[116,111,115,151,1,2,3,4,51,52,57,5,53,54,6,7,8,9,12,13,14,15,16,17]
 need(re.findall('Unsupported import: (.*)',s)==['WSOCK32.dll!'+str(z) for z in ids] and 'Import diagnostics stopped after 24 unresolved entries' in s,'first rejection set')
 need('M8_PROCESS_FAULT' not in t and 'M142_ROOT_EXIT pid=0x0000000000000008 code=0x0000000000000001' in t and 'M8_JOB_FAILED code=0x0000000000000001' in t,'exit')
validate(x,t,cpu)
for i in range(46):
 y=copy.deepcopy(x);s=t;z=cpu
 if i<35:y['run']['disk']['hashes'][root+sorted(fixture['files'])[i]]['sha256']=''
 elif i==35:s+=' ERROR_IO_DEVICE 1117'
 elif i==36:y['runtime']={}
 elif i==37:z=[]
 elif i==38:y['run']['worker']=''
 elif i==40:y['before']['hashes'].pop(root+'dependentlibs.list')
 elif i==41:y['boot1-end']['hashes'][root+'dependentlibs.list']['sha256']=''
 elif i==42:y['before']['files'].append('other')
 elif i==43:y['before']['hashes'][root+'product.bin']['size']=0
 elif i==44:y['run']['worker']=y['run']['worker'].replace('!116','!114')
 elif i==45:y['run']['worker']=y['run']['worker'].replace('Mapped PE image: nss3.dll','')
 else:s=s.replace('M142_ROOT_EXIT','')
 try:validate(y,s,z)
 except ValueError:continue
 raise ValueError('mutation accepted '+str(i))
print('Failed isolated start recorded. 35 original PE hashes verified. 46 mutations rejected. No marker for 1117.')

obs=read('observed.json')
need(cpu and len(cpu)==1 and obs[0]['targets']=={str(0x10005b1f2):'MessageBoxW'} and len(obs)==2 and 'T02thread' in obs[1]['error'],'diagnostic limitation')
print('No message observed before the external stop. Observer reported T02 on final capture.')
