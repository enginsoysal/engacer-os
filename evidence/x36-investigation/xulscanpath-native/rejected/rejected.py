from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='4a0f03f6d5c0783599d47fb62e3423577a2bb6486bbc79a3f804da2e6c97ad83','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'crt-stdio':'__stdio_common_vswscanf','core-path':'PathCchCanonicalize'}
 for dll,names in expected.items():
    block=re.search(r'Name: api-ms-win-'+dll+r'-l1-1-0.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='252c6aa603138d32ad55c0adeb0df96ce72aaf7f' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 errors=compare(raw)
 if verbose:print('differences',len(errors),errors[:18])
 need(errors==[(36, 2, 0, 1, 0, []), (74, 2, 0, 1, 0, []), (82, 0, 0, 0, 0, [(16, 165, 0), (17, 165, 0)]), (84, 0, 0, 0, 0, [(14, 165, 101), (15, 165, 0), (16, 165, 101), (17, 165, 0), (18, 165, 110), (19, 165, 0)]), (85, 0, 0, 0, 0, [(14, 165, 0), (15, 165, 0)]), (88, 0, 0, 0, 0, [(20, 165, 101), (21, 165, 0), (22, 165, 114), (23, 165, 0), (24, 165, 92), (25, 165, 0)]), (90, 0, 0, 0, 0, [(22, 165, 0), (23, 165, 0)]), (92, 0, 0, 0, 0, [(24, 165, 0), (25, 165, 0), (26, 165, 0), (27, 165, 0), (28, 165, 0), (29, 165, 0)]), (94, 0, 0, 0, 0, [(42, 165, 0), (43, 165, 0)]), (95, 0, 0, 0, 0, [(30, 165, 97), (31, 165, 0), (32, 165, 114), (33, 165, 0), (34, 165, 101), (35, 165, 0)]), (96, 0, 0, 0, 0, [(16, 165, 114), (17, 165, 0), (18, 165, 118), (19, 165, 0), (20, 165, 101), (21, 165, 0)]), (106, 0, 0, -2147024774, 0, [(8, 67, 0), (14, 122, 97)]), (107, 0, 0, 0, 0, [(18, 165, 0), (19, 165, 0)]), (108, 0, 0, 0, 0, [(18, 165, 0), (19, 165, 0)]), (111, -2147024774, 0, 0, 0, [(8, 0, 67)])] and sha(raw)=='6a1d40418c316d60a96a06ad1cadc0f4955f395ee97c015313f69f47931b3d9a','unexpected differences')
def compare(raw):
 oracle=read('expected.json')
 results=list(struct.iter_unpack('<ii96s',raw))
 need(len(results)==len(oracle)==113,'length')
 delta=[]
 for i,((r,e,b),(r0,e0,h)) in enumerate(zip(results,oracle)):
    if [r,e,b.hex()]!=[r0,e0,h]:
        dif=[(j,g,h) for j,(g,h) in enumerate(zip(b,bytes.fromhex(h))) if g!=h]
        delta.append((i,r,e,r0,e0,dif[:6]))
 return delta
validate(x,log,cpu,True)
for i in range(342):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<339:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[i//3*104+(0,4,16)[i%3]]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==339:q['runtime']={}
 elif i==340:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('76 scans and 37 canonical paths. 342 mutations rejected. No marker for 1117.')


import subprocess,sys
run=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True)
need(run.returncode!=0 and b'ValueError: scan result differences' in run.stderr,'strict verification unexpectedly passed')
