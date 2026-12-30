from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='b2c5dbbed90ec9c2be1e29b5126f225ba5179be65ed65f6fb8521cdfaeb29912','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'time':'__timezone __tzname _ftime64 _gmtime64 _gmtime64_s _localtime64 _tzset wcsftime _mktime64','environment':'_putenv_s'}
 for dll,names in expected.items():
    block=re.search(r'Name: api-ms-win-crt-'+dll+r'-l1-1-0.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='bcb324fba2d9e798654c268dfb1ead6da890e7af' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 return raw
def compare(raw):
 expected=read('expected.json')+[1,0,1,17,1,1]
 measured=struct.unpack('<3650q',raw)
 need(len(expected)==3638,'samples')
 times=[]
 for k in (3638,3644):
    before,seconds,ms,tz,dst,after=measured[k:k+6]
    time=seconds*1000+ms
    need(0<=ms<1000 and tz==dst==0 and 0<seconds and 0<=after-before<=50000000 and before//10000<=time+11644473600000<=after//10000,'clock sample')
    times.append(time)
 need(times[1]-times[0]>=1000,'clock progression')
 return [(i,g,e) for i,(g,e) in enumerate(zip(measured,expected)) if g!=e]
def gate(q,t,f,verbose=False):
 bad=compare(validate(q,t,f))
 if verbose:print('differences',len(bad),bad[:20])
 need(not bad,'time differences')
gate(x,log,cpu,True)
positions=[908*z+r for z in range(4) for r in [1,2,10]+[18+88*k+i for k in range(10) for i in [0,5,10,19,25,29,30,78,79]]+[898,906]]+[3638,3639,3642,3645,3646,3638-3]
for i in range(len(positions)+3):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<len(positions):
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[8*positions[i]+6]^=64
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==len(positions):q['runtime']={}
 elif i==len(positions)+1:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:gate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('8 new imports, 3650 fields and',i+1,'mutations rejected. No marker for 1117.')

