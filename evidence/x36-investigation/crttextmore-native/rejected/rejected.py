from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='01a22d9f7d5d015bfcfd5c9c05b8754ecbc2341995b96b10454f2c0b064104f3','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'string':'strcpy _wcsnicmp towlower wcsncmp wcstok_s','math':'ceilf nan nanf'}
 for dll,names in expected.items():
    block=re.search(r'Name: api-ms-win-crt-'+dll+r'-l1-1-0.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='bbd3139811f987eb32432d0a23456a07ed4042f7' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 diff,case_diff=compare(x)
 need(diff==expected_delta and case_diff==mapping,'rejection delta changed')
import subprocess,sys
expected_delta=[(i,0,1) for i in [12,16,20,24,32]]
mapping=[tuple(p) for p in read('differences.json')]
need(len(mapping)==247 and all(i==e and i!=g for i,e,g in mapping),'mapping delta')
run=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True,text=True)
need(run.returncode!=0 and run.stderr.strip().endswith('ValueError: Windows mismatch '+repr((expected_delta,247))),run.stderr)
validate(x,log,cpu,True)
for i in range(333):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<330:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    ix=i if i<327 else 511+i-327
    raw[ix*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==330:q['runtime']={}
 elif i==331:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Rejected five signs and 247 lower-case mappings. 333 mutations rejected. No 1117 marker.')

