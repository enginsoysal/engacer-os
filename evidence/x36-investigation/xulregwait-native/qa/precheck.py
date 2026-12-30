from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='64488b52674b93dc9355b4428093b04f7a0437e0498759eaedb4bbc0466cc0af','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'KERNEL32':'CloseHandle CreateFileW ExitProcess GetLastError SetLastError WriteFile CreateThread Sleep GetCurrentThreadId GetTickCount SetEvent WaitForSingleObject RegisterWaitForSingleObject UnregisterWait UnregisterWaitEx SetWaitableTimerEx CreateWaitableTimerW CancelWaitableTimer CreateEventW'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='9ef198aeb828e5a8ee92afb0f05f0e449204caab' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 need(sha(seed)==read('vri64/fixtures.json')['challenge'] and list(map(int,(w/'seed.h').read_text().split(',')))==list(seed),'seed')
 need(docs+'restart.bin' not in x['before']['files'],'prior data file')
 def payload(name):
    p=docs+name+'.bin'
    obj=run['disk']['hashes'][p]
    raw=bytes.fromhex(obj['hex'])
    need(obj==x['boot1-end']['hashes'][p] and sha(raw)==obj['sha256'] and len(raw)==obj['size'],'disk integrity')
    return raw
 raw=payload('report')
 words=list(struct.unpack('<256I',raw))
 def post(i):return [1,0,i]
 def inactive(i):return [1,258,0,i]
 oracle=[words[0],1,1]+post(1)+post(2)+[1,0,6]+inactive(2)
 oracle+=[1]+post(3)+inactive(3)+[1]
 wait=len(oracle)+2
 oracle+=[1,0,words[wait],4,1]
 oracle+=[1]+post(5)+[0,997,258,0,1,0,1]+inactive(5)
 oracle+=[1]+post(6)+[1,0,258,0,1,0,1,1,0,6]+inactive(6)
 oracle+=[1,0,50,0,50,1,258,0]
 timer=len(oracle)
 oracle+=[words[timer],258,1,1,258,1]+[1]*5
 oracle.extend([0]*(95-len(oracle))+[len(oracle)])
 for i,idx in enumerate([0,0,1,2,3,4]):
    oracle.extend([1,int(idx==2),words[98+10*i],1,seed[idx],0,0,0,0,0])
 oracle+=[0]*44+[1,1]
 oracle.extend([0]*(256-len(oracle)))
 errors=[(i,hex(j),hex(k)) for i,(j,k) in enumerate(zip(words,oracle)) if j!=k]
 ids=[words[i] for i in [0,98,108,118,128,138,148]]
 if verbose:print('differences',errors,'TIDs',ids,'elapsed',wait,timer,words[wait],words[timer])
 need(not errors and 160<=words[wait]<5000 and 250<=words[timer]<5000 and all(ids) and ids[0] not in ids[1:],'registered wait evidence')
validate(x,log,cpu,True)
for i in range(259):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<256:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    if i in (0,27,71,98,108,118,128,138,148):raw[i*4:i*4+4]=bytes(4)
    else:raw[i*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==256:q['runtime']={}
 elif i==257:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Registered waits and timer, 259 mutations rejected. No marker for 1117.')
