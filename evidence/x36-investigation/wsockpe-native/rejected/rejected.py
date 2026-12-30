from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='5e7b70052c6957ff02e37071e80af0bc38d48f61451cf1bff9f241e8d4d419b3','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 ords=read('ordinals.json')
 need(ords['wsock32']['exports']['12']=='ioctlsocket' and ords['wsock32']['exports']['10']=='inet_addr' and ords['ws2_32']['exports']=={'10':'ioctlsocket'} and len(ords['wsock32']['exports'])==29,'Windows host reference')
 for dll in ['WSOCK32','WS2_32']:
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall(r'Symbol:  \((\d+)\)',block[1]))==sorted(ords[dll.lower()]['exports']),'static ordinals '+dll)
 need(native['source']=='254938c73b653b088acc1767cf24e4c06a613675' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
 need(x['runtime']==native['runtime'] and x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk'],'baseline')
 need(not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',log,re.I),'guest health')
 root='/Applications/Windows/'+case['product']+'/'
 need(x['before']['hashes']['/Users/Owner/Downloads/vriqa.msi']['sha256']==case['sha256'],'MSI')
 need(docs+'report.bin' not in x['before']['files'],'prior report')
 for disk in (x['install-vriqa']['disk'],x['boot1-end']):
    need(root+'product.bin' in disk['hashes'],'registration')
    for f,digest in case['files'].items():need(disk['hashes'][root+f]['sha256']==digest,'changed fixture')
 run=x['run']
 pe=read('wsock32-mapped.json')
 need(pe['runtime']==native['runtime']['/System/Windows/runtime8.elf'],'mapped DLL')
 declared={int(k):v for k,v in ords['wsock32']['exports'].items()}
 symbols={k['ordinal']:k['name'] for k in pe['exports']}
 need({n:v for n,v in declared.items() if symbols.get(n)!=v}=={10:'inet_addr',11:'inet_ntoa'},'missing export set')
 need(not cpu and 'M142_ROOT_EXIT pid=0x000000000000000a code=0x0000000000000001' in log[run['start']:run['end']] and 'M8_JOB_FAILED code=0x0000000000000001' in log,'rejection')
 need(re.findall('Unsupported import: (.*)',run['worker'])==['WSOCK32.dll!10','WSOCK32.dll!11'] and 'Mapped PE image: wsock32.dll' in run['worker'],'actual missing imports')
 need(docs+'report.bin' not in x['boot1-end']['files'],'unexpected report')
validate(x,log,cpu)
for i in range(6):
 y=copy.deepcopy(x);t=log;f=cpu
 if i==0:y['runtime']={}
 elif i==1:t+=' ERROR_IO_DEVICE 1117'
 elif i==2:t=t.replace('M142_ROOT_EXIT','')
 elif i==3:y['run']['worker']=y['run']['worker'].replace('!11','!12')
 elif i==4:y['boot1-end']['files'].append(docs+'report.bin')
 else:f=[{}]
 try:validate(y,t,f)
 except ValueError:continue
 raise ValueError('mutation accepted')
import subprocess,sys
p=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True,text=True)
need(p.returncode and 'ValueError: guest health' in p.stderr,'original verifier did not reject')
print('Rejected before application entry. WSOCK32 ordinals 10 and 11. Six mutations rejected. No 1117.')
