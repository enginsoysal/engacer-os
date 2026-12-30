from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='045f4749df074b63e7da11ed7ce47218a96e6eb156610e833b0669fced0d5583','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'KERNEL32':'CloseHandle CreateFileW ExitProcess GetLastError GlobalReAlloc GlobalAlloc GlobalHandle GlobalSize GlobalFlags GlobalFree GlobalUnlock GlobalLock WriteFile'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='2182dbcdd96bca4e2334c572b4481f532f0fc82f' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 words=list(struct.unpack('<128I',raw[:512]))
 oracle=[1]
 ref=bytearray(4096)
 for j in range(2):
    oracle.extend([1,1,1,1-j,1,1,8,1,1,1,1,1,1,1,1,0,146,1,1,1]+[1,0,1,0]*3)
    oracle.extend([1] if j else [1,0,0x4000,1,157,1,1,1,0,1,1,1,6])
    data=bytes((seed[(i+j*25)%128]+i*39+j*11)&255 for i in range(512))
    for pos,n in [(128,512),(256,512),(384,231)]:
        start=(pos+(64 if pos==384 else 384)*j)*4
        ref[start:start+n]=data[:n]
 oracle.append(1)
 oracle.extend([0]*(127-len(oracle))+[len(oracle)])
 ref[3072:]=bytes((seed[i%128]^i)&255 for i in range(1024))
 errors=[(i,hex(j),hex(k)) for i,(j,k) in enumerate(zip(words,oracle)) if j!=k]
 if verbose:print('differences',errors,'pattern and neighbor',ref[512:]==raw[512:])
 need(not errors and ref[512:]==raw[512:],'Global data mismatch')
validate(x,log,cpu,True)
for i in range(1027):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<1024:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[i*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==1024:q['runtime']={}
 elif i==1025:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Global realloc with adjacent control, 1027 mutations rejected. No marker for 1117.')
