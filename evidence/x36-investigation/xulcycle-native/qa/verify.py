from functools import lru_cache
@lru_cache(None)
def calculate(z):
 for _ in range(2000000):z=(1664525*z+1013904223)&0xffffffff
 return z
from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='dbb8c30aaa4d00626ed778a21e43b166115537acbcb7ef449c26240fca4b0710','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'KERNEL32':'CloseHandle CreateFileW CreateThread ExitProcess GetCurrentProcess GetCurrentThreadId GetExitCodeThread GetLastError QueryProcessCycleTime SetLastError WaitForSingleObject WriteFile'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='de37619db112f4baf071f8c41384d61cd1554c0d' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 samples=[words[i+1]+(words[i+2]<<32) for i in [1,5,9,13,17,23]]
 if verbose:print('raw records',words[:30],'samples',samples)
 need(words[0] and words[8] and words[0]!=words[8]==words[16],'threads')
 need(all(words[i]==1 for i in [1,5,9,13,17,23]),'success')
 a,b,c,d,e,f=samples
 need(a<b<=c<d<=e<=f,'monotonic worker and main')
 need(words[20:23]==(1,217,1) and words[26:30]==(0,0xeeff1234,0xaabbccdd,6),'exit, close and failure')
 need(words[30:]==(0,)*481+(30,),'word count')
 for i,j in [(4,0),(12,47)]:
    z=seed[j]
    need(words[i]==calculate(z),'CPU work')
validate(x,log,cpu,True)
for i in range(515):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<512:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    if i==0:raw[:4]=bytes(4)
    elif i in [2,3,6,7,10,11,14,15,18,19,24,25]:
       off=(i&~1)*4
       raw[off:off+8]=bytes([255 if i<24 else 0])*8
    else:raw[i*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==512:q['runtime']={}
 elif i==513:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Six cycle samples and both CPU results, 515 mutations rejected. No marker for 1117.')
