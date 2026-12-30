from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='a99bc67f1d8c42986fa6554f513312d01fcd3a982b1f842c26f908e59dfa5005','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'ADVAPI32':'AllocateLocallyUniqueId ConvertSidToStringSidA','KERNEL32':'CloseHandle CreateFileW CreateProcessW CreateThread ExitProcess GetCommandLineW GetCurrentProcessId GetCurrentThreadId GetExitCodeProcess GetLastError GetModuleFileNameW LocalFree SetLastError WaitForSingleObject WriteFile'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='5cecc7f139c87cfb7da0efc7721f079ccfb35711' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 ids=[]
 need('M142_CHILD_CREATED command=0x0000000000000003 pid=0x000000000000000b' in log[run['start']:run['end']] and 'M142_CHILD_EXIT pid=0x000000000000000b code=0x0000000000000017' in log[run['start']:run['end']],'child trace')
 parent=struct.unpack('<1280I',raw)
 for child,report in enumerate([raw,payload('restart')]):
    words=struct.unpack('<1280I',report)
    need(0 not in words[8:11] and len(set(words[8:11]))==3 and words[9:11]==words[4:6] and (not child or words[8]==parent[3]),'worker IDs')
    oracle=[0]*1280
    oracle[:11]=[child,10+child,0 if child else 11,0 if child else words[3],*words[4:6],0,998,*words[8:11]]
    oracle[12:15]=[80]*3
    oracle[16]=0 if child else 23
    oracle[768:1248]=words[768:1248]
    ids.extend(struct.unpack_from('<240Q',report,768*4))
    for j,(b,ok,e,s) in enumerate(read('expected.json')):
        start=32+80*j
        oracle[start:start+4]=[ok,e,ok,len(s)]
        oracle[start+4:start+68]=struct.unpack('<64I',s.encode().ljust(256,b'\0'))
    diff=[(i,a,b) for i,(a,b) in enumerate(zip(oracle,words)) if a!=b]
    if verbose:print('child' if child else 'parent','differences',len(diff),diff[:10])
    need(not diff,'SID or LUID contract mismatch')
 need(0 not in ids and len(set(ids))==480,'nonunique ID')
validate(x,log,cpu,True)
for i in range(515):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<512:
    path=docs+('report.bin' if i%2==0 else 'restart.bin')
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    if i<480:
        j=(i//2)*8+3072;k=(i//2+1)%240*8+3072
        raw[j:j+8]=raw[k:k+8]
    else:raw[(32+80*((i//2)%9)+4)*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==512:q['runtime']={}
 elif i==513:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Six threads across two processes, 480 distinct LUIDs, SID text, 515 mutations rejected. No marker for 1117.')
