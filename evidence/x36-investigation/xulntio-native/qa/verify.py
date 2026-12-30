from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='668a81f919e3b16998e467e116220312a0cecb5a191f55a24fea4c0fe367768a','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'NTDLL':'NtReadFile NtWriteFile','KERNEL32':'CloseHandle CreateEventW CreateFileW ExitProcess GetLastError ReOpenFile SetFilePointerEx SetLastError WaitForSingleObject WriteFile'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='4165d2fe28ff0ed8df7786bec3f106403d85fdcc' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 words=struct.unpack('<512I',raw)
 def io(n,status=0):return [status,status,n,4242,0,258]
 n=12557
 data=bytearray(seed[i%128]^(i//113) for i in range(n))
 oracle=[1,1]+io(n)+[1,n,1,32,1,1,0,1,0]+io(71)+[1,4164,1,n]+io(49)+[1,4213]
 oracle+=io(0,0xc0000022)*2+io(128)+[1,8316,1,4213,1,n]+io(51)+[1,n+51]
 oracle+=io(n+51)+[1,n+51,1,n,0]+io(0,0xc0000011)+[1,1,1]+io(0,0xc0000008)+[1,6,1]
 oracle+=[0]*(511-len(oracle))+[len(oracle)]
 want=bytearray(struct.pack('<512I',*oracle))
 want[768:839]=data[4093:4164]
 want[896:945]=data[4164:4213]
 data[8188:8316]=seed
 data+=seed[12:63]
 oracle=struct.unpack('<512I',want)
 disk=payload('restart')
 if verbose:print('V6 expected and observed',len(data),len(disk),data==disk)
 need(data==disk,'file bytes')
 diff=[(i,a,b) for i,(a,b) in enumerate(zip(oracle,words)) if a!=b]
 if verbose:print('differences',len(diff),diff[:40])
 need(not diff,'nt file mismatch')
validate(x,log,cpu,True)
for i in range(516):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<512:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[i*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==512:q['runtime']={}
 elif i==513:t+=' ERROR_IO_DEVICE 1117'
 elif i==514:
    path=docs+'restart.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex']);raw[8193]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw);q['boot1-end']['hashes'][path]=obj
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('V6 NT file and reopen, 516 mutations rejected. No marker for 1117.')
