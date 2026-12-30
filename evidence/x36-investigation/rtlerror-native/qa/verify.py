from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='1e7c1248e02dc13a3c44da860dd27998fb3def46305170fe68196de82af38001','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'ntdll':'RtlGetLastWin32Error RtlSetLastWin32Error RtlQueryPerformanceCounter RtlQueryPerformanceFrequency'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='61b874039d9eb4ae7c746cc0b198fbf482ca73be' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
 need(x['runtime']==native['runtime'] and x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk'],'baseline')
 need(not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b|M8_JOB_FAILED',log,re.I),'guest health')
 need(len(cpu)>=1 and all(row['cpl']==3 and row['ip']=='0x140001000' and 'DPL=3 CS64' in row['cs'] for row in cpu),'guest-mode entry')
 root='/Applications/Windows/'+case['product']+'/'
 need(x['before']['hashes']['/Users/Owner/Downloads/vriqa.msi']['sha256']==case['sha256'],'MSI')
 need(docs+'report.bin' not in x['before']['files'],'prior report')
 for disk in (x['install-vriqa']['disk'],x['boot1-end']):
    need(root+'product.bin' in disk['hashes'],'registration')
    for f,digest in case['files'].items():need(disk['hashes'][root+f]['sha256']==digest,'changed fixture')
 run=x['run']
 need('PE source path: '+root+'vriqa.exe' in run['worker'] and 'M142_ROOT_EXIT pid=0x000000000000000a code=0x0000000000000000' in log[run['start']:run['end']],'execution')
 path=docs+'report.bin'
 obj=run['disk']['hashes'][path]
 raw=bytes.fromhex(obj['hex'])
 need(obj==x['boot1-end']['hashes'][path] and sha(raw)==obj['sha256'],'integrity')
 o=list(struct.unpack('<48Q',raw))
 a,b,c,d=seed[0]+300,0x81000000+seed[1],0x16000000+seed[2],0xf2000000+seed[3]
 oracle=[a,1,o[2],1,o[2],1,o[6],1,o[8],1,a,a,1,d,d,0,1,b,b,1,o[2],1,o[22],1,b,b,c,c,0,1,63,1,1,o[33],1,o[35],1,o[37],o[38],0,87,87,0,87,87,0,0,0]
 need(o==oracle,repr([(j,a,b) for j,(a,b) in enumerate(zip(o,oracle)) if a!=b]))
 need(o[2]>0 and 0<o[6]<=o[8]<=o[22]<=o[33]<o[35]<=o[37]<2**63,'counter ordering')
 need(140<=o[38]<=5000 and abs(1000*(o[35]-o[33])/o[2]-o[38])<60,'elapsed')
 if verbose:print('frequency',o[2],'delta',o[35]-o[33],'tick delta',o[38])
need(sha(seed)==read('vri64/fixtures.json')['challenge'],'challenge')
validate(x,log,cpu,True)
for i in range(51):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<48:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[8*i+7]^=128
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==48:q['runtime']={}
 elif i==49:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Four native imports. 51 mutations rejected. No 1117 marker.')
