from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='bc7886469d03b2dcf0ce6f57d80551b6b96fe782c3eded58467a05e462a3a12d','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'ADVAPI32':'CreatePrivateObjectSecurityEx DestroyPrivateObjectSecurity'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='550fae6be5cb486d07c35de15b1d88d54f25e278' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 if verbose:print('raw records',words[:8],raw[256:348].hex())
 need(words[:8]==(1,1,92,1,1,0,1336,1) and words[8:64]==(0,)*56 and words[87:]==(0,)*424+(8,),'lifetime, sizing and refusal')
 sd=raw[256:348]
 rev,pad,ctrl,owner,group,sacl,acl=struct.unpack_from('<BBHIIII',sd)
 need(rev==1 and not pad and ctrl==0x8404 and not sacl,'self-relative automatic inheritance')
 need(all(20<=off<=80 and not off%4 for off in [owner,group,acl]) and acl<=44,'bounds')
 def sid(n):return bytes([1,1,0,0,0,0,0,5])+struct.pack('<I',n)
 need(sd[owner:owner+12]==sid(500+seed[1]) and sd[group:group+12]==sid(1000+seed[5]),'creator IDs')
 need(sd[acl:acl+8]==struct.pack('<BBHHH',2,0,48,2,0),'acl')
 for index,kind,flags,mask,key in [(0,1,0,0x120116,2000+seed[2]),(1,0,16,0x120089,3000+seed[4])]:
    start=acl+8+20*index
    need(sd[start:start+20]==struct.pack('<BBHI',kind,flags,20,mask)+sid(key),'ace')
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
print('Private AMD64 descriptors, 515 mutations rejected. No marker for 1117.')

