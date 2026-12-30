from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='27e058d9e9d797ead9530b6be26ce2dc6bc9ad3f3f35a420b46749cec7ef7443','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'ntdll':'RtlGetLastWin32Error RtlSetLastWin32Error memset'}
 expected['KERNEL32']='CloseHandle CreateFileW ExitProcess FreeLibrary GetCurrentProcessId GetLastError GetModuleFileNameW GetModuleHandleA GetProcAddress LoadLibraryA SetLastError VirtualQuery WriteFile'
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='95f916a600d94415de37db2e0e3d6ef00c705c8a' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
 need(x['runtime']==native['runtime'] and x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk'],'baseline')
 need(not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b|M8_JOB_FAILED',log,re.I),'guest health')
 need(len(cpu)>=1 and all(row['cpl']==3 and row['ip']=='0x140001000' and 'DPL=3 CS64' in row['cs'] for row in cpu),'guest-mode entry')
 root='/Applications/Windows/'+case['product']+'/'
 need(x['before']['hashes']['/Users/Owner/Downloads/vriqa.msi']['sha256']==case['sha256'],'MSI')
 need(docs+'restart.bin' not in x['before']['files'],'prior report')
 for disk in (x['install-vriqa']['disk'],x['boot1-end']):
    need(root+'product.bin' in disk['hashes'],'registration')
    for f,digest in case['files'].items():need(disk['hashes'][root+f]['sha256']==digest,'changed fixture')
 run=x['run']
 need('PE source path: '+root+'vriqa.exe' in run['worker'] and 'M142_ROOT_EXIT pid=0x000000000000000a code=0x0000000000000000' in log[run['start']:run['end']],'execution')
 path=docs+'restart.bin'
 obj=run['disk']['hashes'][path]
 raw=bytes.fromhex(obj['hex'])
 need(obj==x['boot1-end']['hashes'][path] and sha(raw)==obj['sha256'],'integrity')
 out=list(struct.unpack('<4096I',raw))
 m=out[0]+(out[1]<<32)
 need(m and m%4096==0 and m not in (0x701e0000,0x70010000),'expected a real aligned mapping')
 need(out[7] in (5,126),'false location refusal '+str(out[7]))
 if verbose:print('mapped',hex(m),'path denial',out[7])
 compare=oracle[:]
 compare[:2]=out[:2];compare[7]=out[7]
 need(out==compare,repr([(j,a,b) for j,(a,b) in enumerate(zip(out,compare)) if a!=b][:35]))
 for stage in [x['run']['disk'],x['boot1-end']]:
    for k,n,digest in [('nttext.bin',section['size'],d['text_sha']),('nthead.bin',d['header_bytes'],d['header_sha'])]:
        need(docs+k not in x['before']['files'] and stage['hashes'].get(docs+k)==dict(size=n,sha256=digest),'mapped bytes '+k)
def fnv(data):
 v=2166136261
 for b in data:v=((v^b)*16777619)&0xffffffff
 return v
d=read('ntdll-mapped.json')
need(d['runtime']==native['runtime']['/System/Windows/runtime8.elf'] and d['runtime']!=d['sha'],'runtime and DLL')
need(sha(seed)==read('vri64/fixtures.json')['challenge'],'challenge')
section=next(j for j in d['sections'] if j['name']=='.text')
oracle=[0]*4096
location='C:\\Windows\\System32\\ntdll.dll'
oracle[2:12]=[1,1,len(location),fnv((location+'\0').encode('utf-16le')),0,0,0,127,0,127]
def memory(protect):return [48,1,1,4096,protect,0x1000000]
oracle[12:18]=memory(2)
oracle[18:30]=[0x5a4d,0x4550,0x8664,len(d['sections']),0x2000,523,d['image_size'],d['header_bytes'],d['header_fnv'],d['ordinal_base'],d['function_count'],len(d['exports'])]
for i,item in enumerate(d['sections']):
 flags=item['flags'];execute=flags&0x20000000;write=flags&0x80000000
 need(not(execute and write),'writable executable')
 at=64+i*12
 oracle[at:at+10]=[fnv(item['name'].encode().ljust(8,b'\0')),item['size'],item['rva'],item['flags']]+memory(32 if execute else 4 if write else 2)
 oracle[at+10]=(item['size']-1)//4096
for i,e in enumerate(d['exports']):
 name=e['name'];idx={'RtlGetLastWin32Error':1,'RtlSetLastWin32Error':2,'memset':3}.get(name,0)
 need(section['rva']<=e['rva']<section['rva']+section['size'],'code export '+name)
 at=256+i*6
 oracle[at:at+6]=[fnv(name.encode()),e['ordinal'],e['rva'],1,1,idx]
 if idx:oracle[32+idx]=oracle[36+idx]=e['rva']
need(len(d['exports'])==50 and all(oracle[33:36]),'required exports')
oracle[40:52]=[seed[0]+300,seed[1]+900,seed[1]+900,1,1,fnv(bytes([147]*4+[0]*520+[147]*4)),1,1,1,997,1,1]
validate(x,log,cpu,True)
fields=list(range(53))+[64+i*12+j for i in range(len(d['sections'])) for j in range(12)]+[256+i*6+j for i in range(len(d['exports'])) for j in range(6)]
fields.remove(1)
for i in fields+[-1,-2,-3,-4,-5]:
 q=copy.deepcopy(x);t=log;f=cpu
 if i>=0:
    path=docs+'restart.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[i*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==-1:q['runtime']={}
 elif i==-2:t+=' ERROR_IO_DEVICE 1117'
 elif i==-3:f=[]
 else:q['run']['disk']['hashes'][docs+('nttext.bin' if i==-4 else 'nthead.bin')]['sha256']=''
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print(len(d['exports']),'exports,',len(fields)+5,'mutations rejected. No 1117 marker.')

