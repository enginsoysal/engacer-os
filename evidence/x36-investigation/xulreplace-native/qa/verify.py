from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='4106f78eca064b815e9236eaeecc9d960687c25de159717dbc1423ad7fab5ba4','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'KERNEL32':'CloseHandle CreateFileW ExitProcess GetFileAttributesW GetFileTime GetLastError ReadFile ReplaceFileA ReplaceFileW SetFileTime WriteFile'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='28e50a88107a88cd2e411514594241faa2636a10' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 other=read('vri64/second.json')['records']
 need(other and all(row['cpl']==3 and row['ip']=='0x140001000' and 'DPL=3 CS64' in row['cs'] for row in other),'cold cpu')
 t=(w/'vri64/boot2.log').read_text()
 need('M7_DESKTOP_READY build='+x['build'] in t and not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b|M8_JOB_FAILED',t,re.I),'cold boot health')
 cold=x['reopened']
 need(cold['boot']==2 and 'PE source path: '+root+'vriqa.exe' in cold['worker'] and re.search(r'M142_ROOT_EXIT pid=0x[0-9a-f]+ code=0x0000000000000000',t[cold['start']:cold['end']]),'repeated launch')
 path=docs+'restart.bin'
 need(path not in x['boot2-begin']['files'] and x['boot2-begin']['hashes'][docs+'report.bin']==run['disk']['hashes'][docs+'report.bin'],'cold transition')
 item=cold['disk']['hashes'][path]
 second=bytes.fromhex(item['hex'])
 need(item==x['boot2-end']['hashes'][path] and sha(second)==item['sha256'] and len(second)==item['size'],'cold report')
 need(x['volume0']==x['volume1']==x['volume2'],'volume identity')
 expected=[];again=[]
 for i in range(4):
    for k in (i,i+4):expected+=[1,111-k,1,1,1]
    expected+=[0,32,1,0,2]+[1]*12+[1,2,1]
    post=[1]*6+[1,2]+([1]*6 if i%2 else [1,2])
    expected+=post;again+=post
    for disk in (run['disk'],x['boot1-end'],x['boot2-begin'],cold['disk'],x['boot2-end']):
        need(docs+'s'+str(i) not in disk['files'],'stale source')
        dest=disk['hashes'][docs+'a'+str(i)]
        need(dest['size']==107-i and dest['sha256']==sha(seed[i+4:111]),'replacement bytes')
        path=docs+'b'+str(i)
        if i%2:need(disk['hashes'][path]['sha256']==sha(seed[i:111]),'backup bytes')
        else:need(path not in disk['files'],'unexpected backup')
 errors=[]
 for ix,(expected,payload) in enumerate(((expected,raw),(again,second))):
    expected+=[0]*(511-len(expected))+[len(expected)]
    errors+=[(ix,i,a,b) for i,(a,b) in enumerate(zip(expected,struct.unpack('<512I',payload))) if a!=b]
 if verbose:print('differences',errors[:40],len(errors))
 need(not errors,'replacement mismatch')
validate(x,log,cpu,True)
for i in range(1028):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<1024:
    path=docs+('report.bin' if i<512 else 'restart.bin')
    boot='run' if i<512 else 'reopened'
    obj=q[boot]['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[(i%512)*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    if i<512:q['boot1-end']['hashes'][path]=obj;q['boot2-begin']['hashes'][path]=obj
    else:q['boot2-end']['hashes'][path]=obj
 elif i==1024:q['runtime']={}
 elif i==1025:t+=' ERROR_IO_DEVICE 1117'
 elif i==1026:
    q['volume1']=[]
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Two cold boots, 1028 mutations rejected. No marker for 1117.')
