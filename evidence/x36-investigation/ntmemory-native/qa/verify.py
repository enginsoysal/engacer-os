from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='f89f0c32935cb7b490c458f38c1d427256d51538261711359619d8526453921a','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'ntdll':'memset memcpy memmove memcmp RtlCompareMemory'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='5de59624ac5a78590869bcaa76042aa185b8b4f4' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 path=docs+'report.bin'
 obj=run['disk']['hashes'][path]
 raw=bytes.fromhex(obj['hex'])
 need(obj==x['boot1-end']['hashes'][path] and sha(raw)==obj['sha256'],'integrity')
 out=list(struct.unpack('<402I',raw))
 need(out==oracle,repr([(j,a,b) for j,(a,b) in enumerate(zip(out,oracle)) if a!=b][:15]))
def fnv(buf):
 h=2166136261
 for b in buf:h=((h^b)*16777619)&0xffffffff
 return h
need(sha(seed)==read('vri64/fixtures.json')['challenge'] and len(seed)==128,'challenge')
oracle=[1,0]
src=bytes((a^i)&255 for i,a in enumerate((seed*5)[:600]))
for mode in (0,1):
 for n in (0,1,7,16,31,255,519,520,521,569):
    dest=bytearray([172]*600)
    dest[5:5+n]=bytes([0 if n==520 else 175])*n
    vals=[n,1,fnv(dest)]
    dest[5:5+n]=src[9:9+n]
    vals.extend([1,fnv(dest),0,n])
    dest[5+n//2]^=128
    sign=0 if not n else 1 if dest[5:5+n]>src[9:9+n] else -1
    vals.extend([sign&0xffffffff,-sign&0xffffffff,n//2])
    for left,right in [(11,5),(5,11),(5,5)]:
        dest[left:left+n]=dest[right:right+n]
        vals.extend([1,fnv(dest)])
    oracle.extend(vals+[0]*4)
validate(x,log,cpu)
for i in range(405):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<402:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[i*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==402:q['runtime']={}
 elif i==403:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('5 static and dynamic exports. 405 mutations rejected. No 1117 marker.')
