from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='f23352d382d7fc56a9d6139d72da31078183d8d145e72192d9dfeeb33b07fc87','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'KERNEL32':'CloseHandle CreateFileW ExitProcess GetLastError SetLastError ReadFile QueryDosDeviceW GetVolumePathNameW K32GetProcessImageFileNameW GetFinalPathNameByHandleW SetCurrentDirectoryW WriteFile'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='4b518990075b8e3ac9a5b1d71ff9f4c657788b5c' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 device=r'\Device\EngacerVolume'
 file=r'\Users\Owner\Documents\restart.bin'
 process=device+r'\Program Files\PosQA\vriqa.exe'
 paths=[r'\\?\C:'+file,device+file,file]
 oracle=[4,len(device)+2,len(device)+2,0,2,0,122,0,122,1,1,1,1,1,0,2,0,206,len(process),0,122,0,6,1,1,128]
 for path in paths:oracle+=[len(path)]+[len(path)+1]*3
 oracle+=[0,50,0,50,1,0,6,1,1,128,1]
 oracle.extend([0]*(127-len(oracle))+[len(oracle)])
 names=['C:\0',device+'\0',device+'\0','C:\\','C:\\','C:','C:\\',process]+paths
 expected=b''.join((s+'\0').encode('utf-16le')+b'qS'*(127-len(s)) for s in names)+b'qS'*256
 errors=[(i,hex(j),hex(k)) for i,(j,k) in enumerate(zip(words,oracle)) if j!=k]
 bad=[(i,raw[512+256*i:512+256*(i+1)].decode('utf-16le','replace').rstrip('\u5371')) for i in range(13) if raw[512+256*i:512+256*(i+1)]!=expected[i*256:(i+1)*256]]
 if verbose:print('differences',errors,'strings',bad,'roundtrip',raw[3840:]==seed)
 need(not errors and not bad and payload('restart')==seed and raw[3840:]==seed,'device path mismatch')
validate(x,log,cpu,True)
for i in range(995):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<992:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[i*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==992:q['runtime']={}
 elif i==993:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Device names and final file paths, 995 mutations rejected. No marker for 1117.')
