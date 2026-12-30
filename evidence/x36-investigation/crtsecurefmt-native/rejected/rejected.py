from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='c61b3d711e07623bc579ba3f6b057b142cfe9ac43050fd18635ace196c70da9b','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'stdio':'__stdio_common_vsnprintf_s __stdio_common_vfwprintf_s fopen fclose'}
 for dll,names in expected.items():
    block=re.search(r'Name: api-ms-win-crt-'+dll+r'-l1-1-0.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='f16eaee8e33161b07f0a275c9ce11145d3bb5d89' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 diff=compare(x)
 need(diff==expected_delta,'rejection delta changed')
import subprocess,sys
neg=[(0,3,255),(1,0,255),(2,0,255),(3,0,255),(4,0,42)]
stream=bytes.fromhex(payload[1])
need(stream.endswith(b'X?Y'),'Windows text sample')
expected_delta=[(43,neg),('file',1,376,sha(stream[:-2]))]
run=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True,text=True)
need(run.returncode!=0 and run.stderr.strip().endswith('ValueError: Windows mismatch '+repr(expected_delta)),run.stderr)
validate(x,log,cpu,True)
for i in range(137):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<134:
    path=docs+('report.bin' if i<132 else 'binary36.bin' if i==132 else 'text36.bin')
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[i//3*120+i%3*4 if i<132 else 72]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==134:q['runtime']={}
 elif i==135:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('1 of 44 C locale comparisons rejected. 137 mutations rejected. No 1117 marker.')
