from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='f1da2000df174cef98a5b68f02cbfe5d9a722b3c5c9c1c00f0eeb842e2d36191','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'KERNEL32':'CloseHandle CreateFileW ExitProcess GetLastError Sleep WaitForSingleObject GetCurrentProcessId GetExitCodeProcess GetModuleFileNameW ReadFile CreateNamedPipeW GetProcessIdOfThread GetNamedPipeServerProcessId GetCurrentThread CreateProcessW GetCommandLineW WriteFile'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='e5786163d23bebf0b160685bf5f0b4c4d1288dab' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 need('M142_CHILD_CREATED command=0x0000000000000003 pid=0x000000000000000b' in log[run['start']:run['end']] and 'M142_CHILD_EXIT pid=0x000000000000000b code=0x0000000000000000' in log[run['start']:run['end']],'child trace')
 failures=[]
 for child,report in enumerate([raw,payload('restart')]):
    words=list(struct.unpack('<64I',report[:256]))
    oracle=[child,10+child,10+child,0,6,0,6,0xabcd,1]
    if not child:oracle+=[0,233,0xabcd,1,11,1,11,258]
    oracle+=[1,10,0,998,1,128,1,128]
    if not child:oracle+=[0,1,0,11,1,0,6,1]
    oracle+=[1,0,6,0xabcd]
    oracle.extend([0]*(63-len(oracle))+[len(oracle)])
    expected=(bytes(v^217 for v in seed) if child else seed).ljust(256,b'\0')
    errors=[(i,hex(j),hex(k)) for i,(j,k) in enumerate(zip(words,oracle)) if j!=k]
    if verbose:print('child' if child else 'parent','differences',errors,'pipe data',expected==report[256:])
    failures.append(bool(errors) or expected!=report[256:])
 need(not any(failures),'thread process or pipe server mismatch')
validate(x,log,cpu,True)
for i in range(259):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<256:
    path=docs+('report.bin' if i<128 else 'restart.bin')
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[(i%128)*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==256:q['runtime']={}
 elif i==257:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Child and parent pipe and thread identity, 259 mutations rejected. No marker for 1117.')
