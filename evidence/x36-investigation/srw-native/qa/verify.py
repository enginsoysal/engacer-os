from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='9876f1cc604da94d3bda3f29c6396d87b91e33ae7c4370dd5a33e7f27fc444a3','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'ntdll':'RtlInitializeSRWLock RtlAcquireSRWLockExclusive RtlAcquireSRWLockShared RtlTryAcquireSRWLockExclusive RtlTryAcquireSRWLockShared RtlReleaseSRWLockExclusive RtlReleaseSRWLockShared RtlInitializeConditionVariable RtlWakeConditionVariable RtlWakeAllConditionVariable RtlSleepConditionVariableSRW'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='580678afaa0cf54ec41b1226ca060e6ce0c49d3f' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 out=list(struct.unpack('<64I',raw))
 oracle=[1,258,707,out[3],0,0xc000000d,707,258,708,0,1,2,0,709,seed[0]+1,0]
 for i,words in enumerate([[0,0,0,0],[0,1,0,0],[0,709,seed[1]+1,0],[1,710,seed[1]+1,0]]):
    oracle.extend(words+[0,1,41+i,1,0,0,0,0])
 need(45<=out[3]<8000 and out==oracle,'received '+str(out))
need(sha(seed)==read('vri64/fixtures.json')['challenge'],'challenge')
validate(x,log,cpu)
for i in range(67):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<64:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[i*4+(3 if i==3 else 0)]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==64:q['runtime']={}
 elif i==65:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Eleven native imports. 67 mutations rejected. No 1117 marker.')
