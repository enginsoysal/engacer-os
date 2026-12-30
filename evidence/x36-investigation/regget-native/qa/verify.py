from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='4ada6947470f1e29910771a4d566b91d5ae3db52903275e1d71ba51e8313a377','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'ADVAPI32':'RegCreateKeyExW RegSetValueExW RegCloseKey RegGetValueW'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='85156009acfe1b46ad8634d737ce14a21e38b80a' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 rows=[[a,b,c,buf.hex()] for a,b,c,buf in struct.iter_unpack('<III56s',raw)]
 need(len(rows)==len(oracle)==21,'count')
 return [(i,g,e) for i,(g,e) in enumerate(zip(rows,oracle)) if g!=e]
oracle=read('oracle.json')
if __name__=='__main__':
 differences=validate(x,log,cpu)
 need(not differences,repr(differences))
for i in range(24):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<21:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[i*68]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==21:q['runtime']={}
 elif i==22:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:
    need(any(j==i for j,g,e in validate(q,t,f)),'no drift') if i<21 else validate(q,t,f)
 except ValueError:
    if i>=21:continue
    raise
 if i<21:continue
 raise ValueError(f'accepted mutation {i}')
print('24 negative controls. No 1117 marker.')

