from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='97f34e905c4eeb55add8634e6193fb38aec18da8ff41dce6a0ba76bc88eff5fe','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'KERNEL32':'CloseHandle CreateEventW CreateFileMappingW CreateFileW CreateMutexA CreateMutexW CreateNamedPipeW ExitProcess GetComputerNameExA GetComputerNameExW GetComputerNameW GetLastError MapViewOfFile OpenEventA OpenFileMappingA QueryFullProcessImageNameA QueryFullProcessImageNameW ReadFile ReleaseMutex ResetEvent SetEvent UnmapViewOfFile WaitForSingleObject WaitNamedPipeA WaitNamedPipeW WriteFile'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='3b8418b13d1111029ee868299815fc85dd0810e2' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 v=[1,183,1,0,1,1,1,0,2,1,258,1,0,1,258,1,1,0,2,1,1,1,1,1,1]
 v+=[0,2,1,1,0,1,0,1,1,0,19,0,121,1,1,0,2]
 v+=[1,0,1,0,1,1,0,1,7,0,234,0,111,8,8,77,88,0,87]
 v+=[1,0,1,0,1,0,122,131,1,0,6,0,87]
 oracle=v+[0]*(127-len(v))+[len(v)]
 errors=[(i,j,k) for i,(j,k) in enumerate(zip(words,oracle)) if j!=k]
 path=raw[768:].split(b'\0')[0]
 if verbose:print('differences',errors,'count',len(v),'name',raw[672:688],'path',path,'map and pipe',raw[512:640]==seed,raw[640:659]==seed[:19])
 need(not errors,'object results')
 need(raw[512:640]==seed and raw[640:659]==seed[:19] and not any(raw[659:672]),'shared bytes and pipe')
 need(raw[672:688]==b'ENGACER'+bytes(9) and not any(raw[688:768]),'computer name')
 need(path.startswith(b'C:\\') and path.endswith(b'\\vriqa.exe') and len(path)>13 and not any(raw[768+len(path):]),'name')
validate(x,log,cpu,True)
for i in range(175):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<172:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[i*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==172:q['runtime']={}
 elif i==173:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Named object and ANSI comparisons. 175 mutations rejected. No marker for 1117.')
