from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='911998f1237d45770ec86ba237b1e4eea6310a5b26516c76c676d8ad4fcfa18a','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'KERNEL32':'CloseHandle CreateFileW ExitProcess GetLastError SetLastError WriteFile CreateThread Sleep GetCurrentThreadId GetTickCount SetEvent WaitForSingleObject CreateThreadpoolWait SetThreadpoolWait CloseThreadpoolWait WaitForThreadpoolWaitCallbacks TrySubmitThreadpoolCallback CreateEventW'}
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
 oracle=[words[0],1]+[0,87,0,50]*2+[1,0,1,1]+[1,0,1]+[1,258,0,1]*2
 oracle.extend([0,words[26],2,1,0,3,1,0,258,0,1,0,1,1,1,258,0,3,1,1,1,1])
 oracle.extend([0]*(95-len(oracle))+[len(oracle)])
 for i,result in enumerate([0,258,0]):
    oracle.extend([1,1,1,result,words[100+10*i],1,seed[19*i],0,0,0])
 oracle+=[0]*18+[1,1,words[146],1,seed[7],0,0,1]
 oracle.extend([0]*(256-len(oracle)))
 errors=[(i,hex(j),hex(k)) for i,(j,k) in enumerate(zip(words,oracle)) if j!=k]
 ids=[words[i] for i in [0,100,110,120,146]]
 if verbose:print('differences',errors,'TIDs',ids,'elapsed',words[26])
 need(not errors and 165<=words[26]<5000 and all(ids) and ids[0] not in ids[1:],'threadpool wait evidence')
validate(x,log,cpu,True)
for i in range(259):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<256:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    if i in (0,26,100,110,120,146):raw[i*4:i*4+4]=bytes(4)
    else:raw[i*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==256:q['runtime']={}
 elif i==257:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Threadpool wait and asynchronous submission, 259 mutations rejected. No marker for 1117.')
