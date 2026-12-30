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
 need(native['source']=='9ef198aeb828e5a8ee92afb0f05f0e449204caab' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in t,'source/guest')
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
 need(prior['build']=='29e5257a5902561b7b96c7852b1084f4' and prior['proof']['clone_sha256']==x['proof']['clone_sha256'],'control build')
 need('M142_ROOT_EXIT pid=0x0000000000000008 code=0x00000000000000ff' in pt and not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',pt,re.I),'prior launch')
 extra=root+'dependentlibs.list'
 expect=ref['items']['core/dependentlibs.list']
 need(expect==dict(size=55,sha256='612e53338b53449be39f2e9086e15edc7bb3e7aa56c9d65a9d53b9eb3c3cc77d'),'supplier item')
 base=prior['before']
 need(extra not in base['files'] and sorted(base['files']+[extra])==x['before']['files'] and base['denied']==x['before']['denied'],'control catalogue')
 merged={**base['hashes'],extra:expect}
 for k in x['runtime']:
    need(x['before']['hashes'][k]['sha256']==x['runtime'][k],'runtime')
    merged[k]=x['before']['hashes'][k]
 need(merged==x['before']['hashes'],'only one new data file')
 for stage in [x['before'],x['boot1-begin'],x['run']['disk'],x['boot1-end']]:
    need(stage['hashes'].get(extra)==expect,'unchanged data')


 import match,collections
 need(hashlib.sha256((w/'slots.json').read_bytes()).hexdigest()=='c325d8818fb4aa36c1a8126eadf62538fea23e798658317fd9f0f0b09e0961c7','source tables')
 need({k:v['hash'] for k,v in match.slots.items()}==files,'original PE hashes')
 table=match.audit(t,s)
 need(table==read('matched.json'),'slot replay')
 module=match.slots['xul.dll']
 need(len(module['imports'])==33 and sum(len(y) for d,y in module['imports'])==1793 and module['size']==181129216,'XUL independent inventory')
 need('Mapped PE image: xul.dll bytes=181129216 source-fnv32=2594005097' in s,'XUL image')
 need(len(table)==6 and sum(len(v) for v in table.values())==139 and len(table['xul.dll'])==78,'complete failure inventory')
 totals=[]
 for name,rows in table.items():
    missing=sum(r[2]=='missing' for r in rows)
    deferred=len(rows)-missing
    if missing or deferred>24:
        totals.append((name,str(sum(len(y) for _,y in match.slots[name]['imports'])),str(missing),str(deferred)))
 need(totals==[('firefox.exe','325','0','36'),('xul.dll','1793','0','78')],'XUL and EXE counts')
 need(re.findall(r'Import totals: (\S+) checked=(\d+) missing=(\d+) unavailable-on-call=(\d+)',s)==totals,'worker totals')
 for kind,label in [('missing','Unsupported import: '),('deferred','Unavailable on call: ')]:
    sample=collections.Counter(z for rows in table.values() for z in [r[3].replace('!#','!') for r in rows if r[2]==kind][:24])
    need(collections.Counter(re.findall(label+r'(.*)',s))==sample,'displayed names '+kind)
 need('M8_PROCESS_FAULT' not in t and 'M142_ROOT_EXIT pid=0x0000000000000008 code=0x0000000000000001' in t and 'M8_JOB_FAILED code=0x0000000000000001' in t,'exit')


 need(hashlib.sha256((w/'prior-matched.json').read_bytes()).hexdigest()=='45c937dcc12dc09f12b1e79ee36ab41bdbb8c418d36b65baa83105c744bb8126','prior source')
 previous=read('prior-matched.json')
 expected='RegisterWaitForSingleObject SetWaitableTimerEx UnregisterWait UnregisterWaitEx'.split()
 changes={}
 for module,slots in [('mozglue.dll',[9]),('firefox.exe',[92,119]),('xul.dll',[223,264,286,287])]:
    rows=previous[module]
    removed=[r for r in rows if r[2]=='deferred' and r[3].split('!')[-1] in expected]
    need([r[1] for r in removed]==slots and all(r[3].lower().startswith('api-ms-win-core-synch-l1-1-0.dll!' if module=='mozglue.dll' else 'kernel32.dll!') for r in removed),'ordinary import delta '+module)
    if module=='xul.dll':need(sorted(r[3].split('!')[-1] for r in removed)==sorted(expected),'target import totals')
    previous[module]=[r for r in rows if r not in removed]
    changes[module]={'resolved-at-bind':removed}
 need(table==previous,'unexpected other changes')
 need(read('delta.json')==changes,'exact delta')

 need('Unavailable Win32 API caller=0x000000011002d7e7 main=0x0000000110000000' in s and 'ABI GPR arguments: 0x000000000000000a 0x0000000000000000 0x0000000000000000 0x0000000000000000' in s,'new call site')
 need('Original delay-load DLL: ADVAPI32.dll symbol: GetSecurityInfo error=127' not in s and '0x00000000c06d007f' not in t,'old exception')
 need(read('callsite.json')==[[0x2d7e7,458776,6,53,'KERNEL32.dll','GetProductInfo']] and [6,53,'deferred','KERNEL32.dll!GetProductInfo'] in table['firefox.exe'],'ordinary import at caller')
validate(x,t,cpu)
for i in range(52):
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
 elif i==44:s=s.replace('PE_IMPORT36','PE_BOGUS36',1)
 elif i==45:s=s.replace(' descriptor=0x',' descriptor=0xff',1)
 elif i==46:s=re.sub(r'(PE_IMPORT36 [^\n]*? slot=0x)',r'\g<1>ff',s,count=1)
 elif i==47:y['run']['worker']=y['run']['worker'].replace('Import totals: xul.dll','Changed xul.dll')
 elif i==48:s=s.replace('PE_IMPORT36 pid=0x0000000000000008','PE_IMPORT36 pid=0x0000000000000007',1)
 elif i==49:y['run']['worker']=y['run']['worker'].replace('11002d7e7','11002d7f0')
 elif i==50:y['run']['worker']=y['run']['worker'].replace('ABI GPR arguments:','Changed:')
 elif i==51:y['run']['worker']+='Original delay-load DLL: ADVAPI32.dll symbol: GetSecurityInfo error=127'
 else:s=s.replace('M142_ROOT_EXIT','')
 try:validate(y,s,z)
 except ValueError:continue
 raise ValueError('mutation accepted '+str(i))
print('Failed isolated start recorded. 35 original PE hashes verified. 52 mutations rejected. No marker for 1117.')

