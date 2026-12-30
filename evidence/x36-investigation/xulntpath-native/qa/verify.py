from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='c10353051bc89a42c26e6c682c0ed4bc499dc583e68a0945094364effc7837a5','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'NTDLL':'RtlInitUnicodeString RtlFreeUnicodeString RtlDosPathNameToNtPathName_U_WithStatus RtlFreeHeap NtClose'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='b022cba6bba627cd8904fb10d93eea61e41a457a' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 words=list(struct.unpack('<160I',raw[:640]))
 oracle=[8,10,1,0x1234,0,0,1,1]
 strings=b''
 for suffix in ('nt-\u0394.txt','restart.bin','q.bin','','deep.txt',None):
    path='\\??\\C:\\Users\\Owner\\Documents\\'+suffix if suffix is not None else ''
    data=path.encode('utf-16le')
    n=len(data)
    strings+=data.ljust(180,b'\0')
    oracle+=[0 if path else 0xc0000033,813,n,n+2 if path else 0,n-len(suffix.encode('utf-16le')) if suffix else 0,int(bool(path)),1,1]
 oracle.extend([0xc000000d]*2+[1,0,874,1,1,128,0,552,0xc0000008,552,0,6,1,332,1])
 oracle.extend([0]*(159-len(oracle))+[len(oracle)])
 errors=[(i,hex(j),hex(k)) for i,(j,k) in enumerate(zip(words,oracle)) if j!=k]
 if verbose:print('differences',errors,'NT bytes',strings==raw[640:],'restart',payload('restart')==seed)
 need(not errors and strings==raw[640:] and payload('restart')==seed,'NT fields, strings and data')
validate(x,log,cpu,True)
for i in range(433):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<430:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[i*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==430:q['runtime']={}
 elif i==431:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('NT strings, heap, handles, 433 mutations rejected. No marker for 1117.')
