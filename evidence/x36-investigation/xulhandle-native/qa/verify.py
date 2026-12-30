from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='5fd88b7dc9186fa4e51afc1a4577dcfdcb7fe36fae4d1ee09fd7a88906ae54d7','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'ADVAPI32':'GetSecurityInfo SetSecurityInfo'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='ac7a508c9341f77d486f26b877eb3653632d9be8' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 null=[0,1,0x80040001,0,0,0,0,1]
 everyone=[0x101,0x01000000,0]
 blocked=[0,1,0x80040001,0,0,0,20,0x300002,2,0x140001,7,*everyone,0x140000,0x10000000,*everyone,1]
 v=[1,5,5,1,1,*null,5,50,0,5,1,6,1,5,50,0,5,0,1,6,1,5,1,5,1,*blocked,1,1,0,1,1,*null,1,1,1,128,1,1,1]
 oracle=v+[0]*(127-len(v))+[len(v)]
 errors=[(i,hex(j),hex(k)) for i,(j,k) in enumerate(zip(words,oracle)) if j!=k]
 if verbose:print('differences',errors,'count',len(v),'metadata',run['access'])
 need(not errors,'security info differences')
 need(raw[512:640]==payload('restart')==seed and not any(raw[640:]),'same bytes')
 need([row['value'] for row in run['access']]==[0,3,0],'real V6 access changes')
 gen=[row['generation'] for row in run['access']]
 need(gen[0]<gen[1]<gen[2] and all(row['sha']==sha(seed) for row in run['access']),'rights and bytes')
 need(docs+'restart.bin' not in x['boot1-end']['denied'],'restored')
validate(x,log,cpu,True)
for i in range(263):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<256:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[i*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==256:q['runtime']={}
 elif i==257:t+=' ERROR_IO_DEVICE 1117'
 elif i==258:f=[]
 elif i==259:q['run']['access'][1]['value']=0
 elif i==260:q['run']['access'][1]['generation']=0
 elif i==261:q['run']['access'][0]['sha']=''
 else:q['boot1-end']['denied'][docs+'restart.bin']=3
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('263 mutations rejected. No marker for 1117.')
