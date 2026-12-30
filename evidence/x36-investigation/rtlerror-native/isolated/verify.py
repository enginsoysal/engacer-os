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
 need(native['source']=='61b874039d9eb4ae7c746cc0b198fbf482ca73be' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in t,'source/guest')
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

 need('Unavailable provider export: kernel32.dll!GetProcessMitigationPolicy' in s and 'Unavailable provider export: user32.dll!SetProcessDpiAwarenessContext' in s,'dynamic lookup')
 need('Unhandled exception code=3221225477 flags=0 parameters=2' in s and 'Registered runtime crash module: mozwer.dll' in s,'exception')
 need('Unavailable on call: ntdll.dll!RtlSetLastWin32Error' not in s and s.count('Unavailable on call:')==64,'observed imports')
 need(t.count('M8_PROCESS_FAULT')==1 and 'M8_PROCESS_FAULT vector=0x000000000000000e rip=0x0000000110186587 address=0x00000000701e0000' in t,'unexpected fault')
 need('M142_ROOT_EXIT pid=0x0000000000000008 code=0x00000000c0000005' in t and 'M8_JOB_FAILED code=0x00000000c0000005' in t,'exit')
 layout=read('layout.json')
 base=0x110000000+((layout['core/firefox.exe']['size']+65535)&~65535)+65536
 offset=0x110186587-base
 need(offset==0x66587 and any(lo<=offset<lo+size for lo,size in layout['core/mozglue.dll']['code_ranges']),'calculated module offset')
validate(x,t,cpu)
for i in range(40):
 y=copy.deepcopy(x);s=t;z=cpu
 if i<35:y['run']['disk']['hashes'][root+sorted(fixture['files'])[i]]['sha256']=''
 elif i==35:s+=' ERROR_IO_DEVICE 1117'
 elif i==36:y['runtime']={}
 elif i==37:z=[]
 elif i==38:y['run']['worker']=''
 else:s=s.replace('M142_ROOT_EXIT','')
 try:validate(y,s,z)
 except ValueError:continue
 raise ValueError('mutation accepted '+str(i))
print('Failed isolated start recorded. 35 original PE hashes verified. 40 mutations rejected. No marker for 1117.')
