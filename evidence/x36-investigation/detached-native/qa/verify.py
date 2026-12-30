from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='cb18dc565fe99f947d04ace5c9d7b0d583d011213890d71981d3719ff98b26cc','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 need('Symbol: CreateProcessW ' in text and 'Symbol: CreatePipe ' in text,'parent imports')
 for bits in (32,64):
    txt=(w/f'vri64/c{bits}.exe.txt').read_text()
    need(('IMAGE_FILE_MACHINE_I386' if bits==32 else 'IMAGE_FILE_MACHINE_AMD64') in txt and 'Symbol: WriteFile ' in txt and 'Symbol: GetStdHandle ' in txt,'child imports')
    if bits==64:need('Symbol: AllocConsole ' in txt,'console support')
 need(native['source']=='4e18a96262b4c1cb69019c5337ecb1e9fa8ff8ff' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 parent=record(x,'report.bin')
 live=log[run['start']:run['end']]
 need(live.count('M142_CHILD_EXIT ')==6,'six exits')
 for i in range(8):
    a=parent[16*i:16*i+16]
    if i<2:
       need(a==[24,0,0,0,0,0,50]+[0]*9,'unsupported combination')
       continue
    size=4 if i%2 else 8
    pid=9+i
    want=[0 if i<4 else 40,1,pid,0,1,size*5,0,0,0]+([1,0,1,int.from_bytes(b'Prob','little'),101,5,0] if i>=6 else [0]*7)
    need(a==want,'launch '+repr((i,a)))
    need(f'M142_CHILD_EXIT pid=0x{pid:016x} code=0x{size*5:016x}' in live,'actual child exit')
    child=record(x,'d%d.bin'%(pid%10))
    off=i in (4,5)
    want=[size,pid]+([0,0,0,1,1,1,0,0] if off else [1,1,1,0,0,0,1,5])
    want+=([int(i>=4),5 if i<4 else 0,1,1,1,1,5,0,0,0] if size==8 else [0]*10)
    need(child==want,'child '+repr((i,child)))
validate(x,log,cpu,True)
for i in range(251):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<248:
    path=docs+('report.bin' if i<128 else 'd%d.bin'%(1+(i-128)//20))
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[(i if i<128 else (i-128)%20)*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==248:q['runtime']={}
 elif i==249:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Six launches, two denials. 251 mutations rejected. No 1117 marker.')
