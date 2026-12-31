from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='cbd61d2a0a49918265a23589142dda1113e4b4a3322df8a229158ff006f95774','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'KERNEL32':'CloseHandle CreateFileW ExitProcess GetLastError WriteFile GetExitCodeProcess GetModuleFileNameW WaitForSingleObject K32GetPerformanceInfo GlobalMemoryStatusEx CreateProcessW GetCommandLineW ResumeThread CreateEventW VirtualAlloc VirtualFree'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='10cbcb00f5687942846d4f1fc8000af77f64832c' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 codes=[0,122,1,1,1,1,0,1,1,1,1,1,1,1,1,1,1,0,1,63,1,1,1,1,1,1]
 if verbose:print('raw records',words[:26])
 need(words[:64]==tuple(codes+[0]*7+[0x7654321]+[0]*30) and words[352:]==(0,)*159+(26,),'results')
 rows=[]
 for j in range(6):
    k=(64+j*48)*4
    size,pad,charge,limit,peak,physical,free,cache,kernel,paged,npage,page,h,p,t,end=struct.unpack_from('<II10Q4I',raw,k)
    length,load,mem,avail,pf,pfa,va,vaf,ext=struct.unpack_from('<II7Q',raw,k+112)
    if verbose:print(j,charge,peak,physical,free,avail//4096,kernel,h,p,t)
    need(size==104 and length==64 and page==4096 and 0<free<=physical==limit and 0<charge<=peak and kernel==npage>0 and cache==paged==0,'counters')
    need(mem==pf==physical*4096 and avail==pfa==free*4096 and load==(physical-free)*100//physical and va>=vaf and not ext,'memory status')
    need(words[k//4+26:k//4+28]==(0x1234,0) and words[k//4+44:k//4+48]==(0x3232,0,0,0),'guards')
    rows.append((charge,free,peak,h,p,t))
 a,b,c,d,e,f=rows
 need(a[1]-b[1]>=1024 and c[1]-b[1]>=1024 and b[0]-a[0]>=1024 and b[0]-c[0]>=1024,'allocated 4MiB')
 need(all(u[2]<=v[2] for u,v in zip(rows,rows[1:])),'peak')
 need(d[3]==c[3]+2 and e[3]>=d[3]+2 and e[4]==d[4]+1 and e[5]==d[5]+1 and f[3:]==c[3:],'live objects')
validate(x,log,cpu,True)
for i in list(range(26))+[64+j*48+i for j in range(6) for i in (0,8,10,12,14,16,20,26,28,30,44)]+[512,513,514]:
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
print('Six performance samples, 95 mutations rejected. No marker for 1117.')

