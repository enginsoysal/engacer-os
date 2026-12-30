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
 need([z['ip'] for z in cpu]==['0x11003b9c0','0x10005b1f2'] and all( z['cpl']==3 and 'DPL=3 CS64' in z['cs'] for z in cpu),'CPL3')

 need(s.count('Unavailable provider export:')==1 and 'Unavailable provider export: user32.dll!SetProcessDpiAwarenessContext' in s,'provider observation')
 need('caller=' not in s and 'OpenProcessToken' not in s,'prior fault')
 need('Mapped PE image: kernel32.dll bytes=49152 source-fnv32=343142428' in s and 'Mapped PE image: ntdll.dll bytes=16384 source-fnv32=4031878450' in s and s.count('Unavailable on call:')==75,'observed imports')
 need('M8_PROCESS_FAULT' not in t and 'M142_ROOT_EXIT pid=0x0000000000000008 code=0x00000000000000ff' in t and 'M8_JOB_FAILED code=0x00000000000000ff' in t,'exit')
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

obs=read('observed.json')
need(len(obs)==3 and obs[0]['targets']=={str(0x10005b1f2):'MessageBoxW'} and obs[2]=={'detach':'OK'},'single observation')
def verify_msg(m):
 need(m==dict(api='MessageBoxW',owner='0x0',pc='0x10005b1f2',style='0x10010',message='0x10a7fd5c0',caption='0x11006b434',title='Firefox',text=''),'changed message')
verify_msg(obs[1])
for k in obs[1]:
 q=dict(obs[1]);q[k]='mutated'
 try:verify_msg(q)
 except ValueError:continue
 raise ValueError(k)
print('Message recorded with an empty body. Eight additional altered fields rejected.')
