from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='4183b402a0657f33d9a314a220634c74f24c6390b900b8787c25768fea9e3d63','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'ntdll':'NtQueryVirtualMemory'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='c83e5eb72459b6cadfcd646cd544b8cbba44a6bd' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 out=list(struct.unpack('<176I',raw))
 oracle=[]
 for i,spec in enumerate([(0,5,2),(1,3,1),(1,1,1),(2,1,2),(3,1,1),(1,3,1),4,3,8,5,13,(4,1,2),187]):
    if isinstance(spec,int):oracle.extend([0xc0000000+spec,912+i,97,1]+[0]*8)
    else:
        page,n,state=spec
        oracle.extend([0,912+i,97 if i==2 else 48,1,page*4096,1,n*4096,state*4096,4 if state==1 else 0,0x20000,48,0])
 oracle.extend([1,1,1,1+(seed[0]&127),0,1+(seed[2]&127),1]+[0]*13)
 need(out==oracle,repr([(j,a,b) for j,(a,b) in enumerate(zip(out,oracle)) if a!=b][:15]))
need(sha(seed)==read('vri64/fixtures.json')['challenge'],'challenge')
validate(x,log,cpu)
for i in range(179):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<176:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[i*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==176:q['runtime']={}
 elif i==177:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Thirteen native queries. 179 mutations rejected. No 1117 marker.')
