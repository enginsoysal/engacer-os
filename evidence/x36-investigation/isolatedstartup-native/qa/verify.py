from pathlib import Path
import json,re,hashlib,copy
w=Path(__file__).parent
def read(name):return json.loads((w/name).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,s):
 if not c:raise ValueError(s)
ref=read('reference.json')
data=read('observation.json')
case=read('fixtures.json')['vriqa']
log=(w/'boot1.log').read_text()
native=read('native.json')
root='/Applications/Windows/'+case['product']+'/'
def validate(x,t,fixture):
 need(native['source']=='be1e1aec73f883c9dd8fdba522d149fa44807bf2' and x['build']==native['build']=='f46048c3f225df03181f5ae8cf827161' and 'M7_DESKTOP_READY build='+x['build'] in t,'source/guest')
 need(x['runtime']==native['runtime'] and x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk'],'guest provenance')
 need(not re.search(r'KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',t,re.I),'guest health')
 need(ref['msi']=='6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681','supplier MSI')
 files={k[5:]:v['sha256'] for k,v in ref['items'].items() if k.count('/')==1 and (k=='core/firefox.exe' or k.lower().endswith('.dll'))}
 need(len(files)==35 and fixture['files']==files,'all original hashes')
 need(x['before']['hashes']['/Users/Owner/Downloads/vriqa.msi']['sha256']==fixture['sha256'],'temporary container')

 for stage in [x['install-vriqa']['disk'],x['run']['disk'],x['boot1-end']]:
    need(root+'product.bin' in stage['files'],'QA container')
    for f,d in files.items():need(stage['hashes'][root+f]['sha256']==d,'fixture drift')
def checkrun(x,t,pid):
 s=x['run']['worker']
 need('PE source path: '+root+'firefox.exe' in s and 'PE source path: '+root+'mozglue.dll' in s,'mapped')
 need('Unavailable on call: ntdll.dll!memset' in s and 'Unavailable provider export: kernel32.dll!GetProcessMitigationPolicy' in s,'diagnostic discrepancy')
 need('caller=0x00000001100281a6 main=0x0000000110000000' in s and ' 0x0000000000000000 0x0000000000000208 ' in s,'return site')
 need(f'M142_ROOT_EXIT pid=0x{pid:016x} code=0x0000000000000001' in t and 'M8_JOB_FAILED code=0x0000000000000001' in t,'failed launch')
 need('M7_DESKTOP_READY build='+native['build'] in t and x['runtime']==native['runtime'] and x['build']==native['build'],'build')
 need(not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',t+'\n'+s,re.I),'guest health')
def both(a,b,c,d,e,f):
 validate(a,b,c);checkrun(a,b,10);checkrun(d,e,8)
 need(d['before']['files']==a['boot1-end']['files'] and d['proof']['source_sha256']==d['proof']['clone_sha256']==read('replay/base.json')['disk'],'restarted')
 for obj in [d['before'],d['run']['disk'],d['boot1-end']]:
    for k,v in c['files'].items():need(obj['hashes'][root+k]['sha256']==v,'repeat drift')
 need(f['records'] and all(z['ip']=='0x11003b9c0' and z['cpl']==3 and 'DPL=3 CS64' in z['cs'] for z in f['records']),'CPL3')
args=[data,log,case,read('replay/observation.json'),(w/'replay/boot1.log').read_text(),read('replay/cpu.json')]
both(*args)
for i in range(41):
 a=copy.deepcopy(args)
 if i<35:a[3]['run']['disk']['hashes'][root+sorted(case['files'])[i]]['sha256']=''
 elif i==35:a[1]+=' ERROR_IO_DEVICE 1117'
 elif i==36:a[4]+=' M8_PROCESS_FAULT'
 elif i==37:a[5]['records']=[]
 elif i==38:a[3]['run']['worker']=''
 elif i==39:a[0]['run']['worker']=a[0]['run']['worker'].replace('0x00000001100281a6','0x0')
 else:a[4]=a[4].replace('M8_JOB_FAILED','')
 try:both(*a)
 except ValueError:continue
 raise ValueError('mutation accepted '+str(i))
print('Two isolated starts both failed. 35 original PE hashes verified. 41 mutations rejected. No marker for 1117.')
