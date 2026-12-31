from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='d05bb91e1326afd7b599be72f2ad85284d6a443a7c929c4b5d5ade6f5b0ef7db','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'KERNEL32':'CloseHandle CreateFileW ExitProcess GetLastError GetTickCount ReadFile WriteFile GetCommState SetCommState GetCommTimeouts SetCommTimeouts'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='abfed0b95c3bf9d51a31cda949a83da997c38a31' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 if verbose:print('raw records',words[:33],raw[256:268].hex(),x.get('uart'))
 need(x['uart']['out']==seed[:12].hex() and x['uart']['in']==seed[39:51].hex(),'host exchange')
 u=x['uart']
 need(u['before']['size']>=12 and len(u['before']['sha256'])==64 and 0<u['start_ns']<u['complete_ns']<u['sent_ns'] and u['eof'] and u['termination'] in ('close','reset') and u['closed_ns']-u['sent_ns']>100000000,'one request then one reply')
 need(x['uart']['device']=='isa-serial,index=1,iobase=0x2f8,irq=3,chardev=qacom','COM2')
 need(100<=words[29]<3000,'empty read timeout')
 oracle=[1,1,5,1,28,1,0,87,1,28,9600,1,8,0,0,1,1,0,0,5000,0,5000,1,12,1,12,1,1,0,words[29],1,0,6]
 oracle+=[0]*(64-len(oracle))+list(struct.unpack('<3I',seed[39:51]))+[0]*444+[33]
 diff=[(i,a,b) for i,(a,b) in enumerate(zip(oracle,words)) if a!=b]
 if verbose:print('differences',len(diff),diff[:40])
 need(not diff,'uart results')
validate(x,log,cpu,True)
for i in range(517):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<512:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    if i==29:raw[116:120]=bytes(4)
    else:raw[i*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==512:q['runtime']={}
 elif i==513:t+=' ERROR_IO_DEVICE 1117'
 elif i==514:q['uart']['out']=''
 elif i==515:q['uart']['in']=''
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Serial exchange, 517 mutations rejected. No marker for 1117.')
