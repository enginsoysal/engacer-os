from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='8eaddf03322c1bd32279a05c77fbd8d591ed61b0321e1a1095f9320d7ba535f6','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'stdio':'__stdio_common_vswprintf __stdio_common_vsnwprintf_s __stdio_common_vfprintf fopen fclose'}
 for dll,names in expected.items():
    block=re.search(r'Name: api-ms-win-crt-'+dll+r'-l1-1-0.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='26f9e8ab16a5ba0db71c166480ec67ea5e96eed4' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
neg=[(0,4,255),(1,0,255),(2,0,255),(3,0,255)]
bad=neg+[(4,0,34),(16,97,0)]
expected_delta=[(22,neg),(23,[(16,0,97),(20,99,0)]),(24,bad),(32,neg),(33,neg),(34,bad),(36,neg)]
run=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True,text=True)
need(run.returncode!=0 and run.stderr.strip().endswith('ValueError: Windows mismatch '+repr(expected_delta)),run.stderr)
validate(x,log,cpu,True)
for i in range(157):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<154:
    path=docs+('report.bin' if i<153 else 'restart.bin')
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[i//3*216+i%3*4 if i<153 else 72]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==154:q['runtime']={}
 elif i==155:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('7 of 51 C locale comparisons rejected, 369 stream bytes. 157 mutations rejected. No 1117 marker.')
