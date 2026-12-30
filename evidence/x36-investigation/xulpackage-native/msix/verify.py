from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='20a7b292957803c1df1adb88cdd097d76d1034b938077966acdf0ca58ffb9986','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'KERNEL32':'CloseHandle CreateFileW ExitProcess GetCurrentPackageFullName GetCurrentApplicationUserModelId WriteFile'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='c74906ff9344afe00db3b33eabd736270d0e0fcb' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
 need(x['runtime']==native['runtime'] and x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk'],'baseline')
 need(not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b|M8_JOB_FAILED',log,re.I),'guest health')
 need(len(cpu)>=1 and all(row['cpl']==3 and row['ip']=='0x140001000' and 'DPL=3 CS64' in row['cs'] for row in cpu),'guest-mode entry')
 records=[p[:-11]for p in x['install-vriqa']['disk']['files'] if p.startswith('/Applications/Windows/{') and p.endswith('/product.bin') and p not in x['before']['files']]
 need(len(records)==1,'registration count')
 root=records[0]
 need(x['boot1-end']['hashes'][root+'.EngacerMSI/source.msix']['sha256']==case['sha256'],'cache')
 need(x['before']['hashes']['/Users/Owner/Downloads/vriqa.msix']['sha256']==case['sha256'],'MSI')
 need(docs+'report.bin' not in x['before']['files'],'prior report')
 for disk in (x['install-vriqa']['disk'],x['boot1-end']):
    need(root+'product.bin' in disk['hashes'],'registration')
    for f,digest in case['files'].items():need(disk['hashes'][root+'Package/'+f]['sha256']==digest,'changed fixture')
 run=x['run']
 need('PE source path: '+root+'Package/vriqa.exe' in run['worker'] and 'M142_ROOT_EXIT pid=0x000000000000000a code=0x0000000000000000' in log[run['start']:run['end']],'execution')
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
 oracle=[]
 for identity in ('Engacer.IndependentProbe_3.5.17.91_x64__d281vtepf6yva','Engacer.IndependentProbe_d281vtepf6yva!Desk42'):
    length=len(identity)+1
    oracle+=[122,length,122,length,0xcccc,0,length]+list(map(ord,identity))+[0]+[0xcccc]*(144-length)
 oracle+=[0]*(511-len(oracle))+[len(oracle)]
 diff=[(i,a,b) for i,(a,b) in enumerate(zip(oracle,words)) if a!=b]
 if verbose:print('differences',len(diff),diff[:40])
 need(not diff,'identity mismatch')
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
print('packaged application, 515 mutations rejected. No marker for 1117.')
