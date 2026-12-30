from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='c12bcae35380f63a7238b8e7a74fe18c66e9126377731720e3b375f00d947491','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'WS2_32':'WSASendMsg WSCEnumProtocols WSCGetProviderInfo WSCGetProviderPath WSAEnumProtocolsW WSAStartup WSACleanup socket bind getsockname getsockopt recvfrom closesocket','KERNEL32':'CloseHandle CreateFileW ExitProcess GetProcAddress LoadLibraryW VirtualQuery WriteFile'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='c4d20e4d60d22e369732f3bf75dacde7316e657b' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 section=read('section.json');loaded=payload('restart')
 need(len(loaded)==section['size'] and sha(loaded)==section['text_sha256'],'mapped .text')
 bad=0xffffffff
 oracle=[0,bad,10055,1256,2,1256,2,1,1,628,2,17,1,1,bad,10014,bad,10105,0,1]
 oracle+=[0x4550,0x8664,0x20b,48,32,1,1,1,1,1]
 oracle+=[bad,10014,bad,10105,0,4,0]
 oracle+=[0,0,16,0x0100007f,1,0,628,1,0,128,128,1,0,0,0]
 oracle+=[0]*(511-len(oracle))+[len(oracle)]
 diff=[(i,a,b) for i,(a,b) in enumerate(zip(oracle,words)) if a!=b]
 if verbose:print('differences',len(diff),diff[:40])
 need(not diff,'NT file mismatch')
validate(x,log,cpu,True)
for i in range(515):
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
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('WS2 provider, 515 mutations rejected. No marker for 1117.')
