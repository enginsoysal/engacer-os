from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='cb85c63416d664a8fa1039b31fa7ce5f5d4289bd825c7c0cbe787316922abada','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
oracle=read('expected.json')
need(len(oracle)==10,'reference')
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'KERNEL32':'CloseHandle GetDynamicTimeZoneInformation GetTimeZoneInformationForYear GetTimeZoneInformation SystemTimeToTzSpecificLocalTime TzSpecificLocalTimeToSystemTime GetLastError SetLastError CreateFileW ExitProcess WriteFile'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='c1f826a719a3a34b4c4ea30f1372111c8acfa517' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 words=struct.unpack('<1024I',raw)
 diff=[]
 expected=bytearray(4096)
 checks=[0,0]
 for i in [0,0,2,6]:
    off=844+12*len(checks)
    if i!=6:
        checks+=[1,0,1]
        struct.pack_into('<16H',expected,off*4,*oracle[i][6],*oracle[0][6])
    else:checks+=[0,50,0]
 def utc(i):
    expected[i*4+4:i*4+10]=b'U\x00T\x00C\x00'
 utc(64);utc(108)
 expected[108*4+172:108*4+178]=b'U\x00T\x00C\x00'
 for i in range(14):
    checks+=oracle[max(0,i-4)][2:4]
    if i<6:utc(220+44*i)
 struct.pack_into('<%dI'%len(checks),expected,0,*checks)
 diff=[(i,a,b) for i,(a,b) in enumerate(zip(struct.unpack('<1024I',expected),words)) if a!=b]
 if verbose:print('differences',len(diff),diff[:10])
 need(not diff,'time zone mismatch')
validate(x,log,cpu,True)
for i in range(515):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<512:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[(i*2963%1024)*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==512:q['runtime']={}
 elif i==513:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('14 annual time zone and 4 clock cases, 515 mutations rejected. No marker for 1117.')
