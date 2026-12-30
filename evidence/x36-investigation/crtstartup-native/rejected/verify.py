from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='76e39ab843a2d8bd9fe252ddeec14b67bbeec0df192ac71305b43edf532f5aad','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'string':'tolower isupper islower strcspn __strncnt wcsnlen _wcsdup wcscpy_s isspace','heap':'realloc _callnewh','runtime':'_errno _beginthreadex _endthreadex _initterm _initterm_e _cexit _set_new_handler'}
 for dll,names in expected.items():
    block=re.search(r'Name: api-ms-win-crt-'+dll+r'-l1-1-0.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='3d8d79307e4b33dd42be56a430d07921b261a4e0' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 obj=run['disk']['hashes'][docs+'report.bin']
 raw=bytes.fromhex(obj['hex'])
 need(obj['sha256']==sha(raw) and obj==x['boot1-end']['hashes'][docs+'report.bin'],'report byte integrity')
 delta=compare(raw)
 need(not delta,'Windows output mismatch '+repr(delta))
validate(x,log,cpu,True)
for i in [*range(1132),*range(1134,1283)]:
 q=copy.deepcopy(x);t=log;f=cpu
 if i<1280:
    obj=q['run']['disk']['hashes'][docs+'report.bin']
    raw=bytearray.fromhex(obj['hex'])
    raw[i*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][docs+'report.bin']=obj
 elif i==1280:q['runtime']={}
 elif i==1281:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('18 imports. 1281 mutations rejected. No 1117 marker.')
