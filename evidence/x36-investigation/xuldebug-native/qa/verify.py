from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='b7f01f52c9247364883ffea1cfe41b0c3482b0105b84a8546153de37113effa5','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'KERNEL32':'CloseHandle CreateFileW ExitProcess GetCurrentProcessId GetCurrentThreadId GetLastError GetStdHandle OutputDebugStringA OutputDebugStringW SetLastError SetStdHandle WriteFile'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='191552fed85f12ef43015896f6df074d20d249be' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 a=bytearray(33+seed[i%128]%94 for i in range(293))
 a[3]=0xe4;a[127:129]=b'\r\n'
 wide=[0x400+seed[i%128] for i in range(293)]
 wide[63:65]=[0xd83d,0xde37];wide[245:247]=[13,10]
 got=[line for line in log.splitlines() if 'W8_DEBUG36' in line]
 want=[]
 for form,data in [('A',b'Check\r\nA'),('W','Line\n\u03a9'.encode('utf-16-le')),('A',a),('W',struct.pack('<293H',*wide))]:
    for j in range(0,len(data),128):
       want.append((form,'more' if j else 'start','end' if j+128>=len(data) else 'next',data[j:j+128]))
 need(len(got)==len(want)==10,'record count')
 for line,expected in zip(got,want):
    m=re.fullmatch(r'W8_DEBUG36 pid=(0x[0-9a-f]+) tid=(0x[0-9a-f]+) ([AW]) (start|more) (end|next) ([0-9a-fA-F]+)',line)
    need(m and int(m[1],16)==10 and int(m[2],16)==words[1]!=0 and (m[3],m[4],m[5],bytes.fromhex(m[6]))==expected,'record content')
 need(payload('restart')==seed,'stdout')
 oracle=[10,words[1],1,1,1,61,0xab4321,0xbc4321,0xcd4321,0xde4321,1,67,1,1]
 oracle+=[0]*(511-len(oracle))+[len(oracle)]
 diff=[(i,a,b) for i,(a,b) in enumerate(zip(oracle,words)) if a!=b]
 if verbose:print('differences',len(diff),diff[:40])
 need(not diff,'output mismatch')
validate(x,log,cpu,True)
for i in range(519):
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
 elif i==514:f=[]
 elif i==515:t=t.replace('W8_DEBUG36','wrong',1)
 elif i==516:t=t.replace(' W more next ',' W more next ff',1)
 elif i==517:t=t.replace('W8_DEBUG36 pid=0x','W8_DEBUG36 pid=0x1',1)
 else:
    path=docs+'restart.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytes.fromhex(obj['hex'])+b'Check'
    obj.update(hex=raw.hex(),sha256=sha(raw),size=len(raw))
    q['boot1-end']['hashes'][path]=obj
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Ten serial records and stdout checked, 519 mutations rejected. No marker for 1117.')
