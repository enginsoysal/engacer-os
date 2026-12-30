from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='155379eebd3d3df1fc84b96a9c78911bd2dc1e8a20a23569bcfc3f19ac8ee19e','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'stdio':'__stdio_common_vfscanf fopen fclose fgetc ftell fseek feof','runtime':'_set_abort_behavior abort'}
 for dll,names in expected.items():
    block=re.search(r'Name: api-ms-win-crt-'+dll+r'-l1-1-0.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='27db4fd843e8ed486531c2d07d90c648de39d3d0' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 need(len(raw)==3616,'fixed output')
 source,flags,expected=read('expected.json')
 need(payload('restart').hex()==source,'test data')
 buf=list(struct.unpack('<24I',raw[:96]))
 need(buf[:8]==flags+[0],repr(buf))
 need(buf[10]>10 and buf[18]>10 and buf[10]!=buf[18],'unique child IDs')
 for i in [8,16]:
    need(buf[i:i+8]==[1,1,buf[i+2],0,1,3,0,0],repr(buf))
 need(payload('silent')==b'','silent file not empty')
 need(payload('noisy')==b'','noisy file not empty')
 need(len(expected)==44,'oracle')
 diffs=[]
 for i,row in enumerate(expected):
    offset=96+80*i
    sample=[*struct.unpack_from('<4i',raw,offset),raw[offset+16:offset+80].hex()]
    if row!=sample:diffs.append((i,sample[:4],row[:4],sample[4]==row[4]))
 idx=[11,12,13,14,15,16,20,21,33,34,35,36,37,38,42,43]
 need([k for k,*_ in diffs]==idx,'Unexpected positions')
 for (i,u,v,same),p in zip(diffs,[4,11,18,18,19,23,8,9]*2):
    need(same and u==v[:2]+[p,v[3]] and v[2]==p-(2 if i in (12,34) else 1),'unexpected mismatch')
validate(x,log,cpu)
for i in range(63):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<60:
    path=docs+('report' if i<57 else ['silent','noisy','restart'][i-57])+'.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    k=96+i*80+(16 if i%2 else 0) if i<44 else (i-44)*4 if i<51 else [32,44,52,64,76,84][i-51] if i<57 else 2
    if i in (57,58):raw.extend(b'test:')
    else:raw[k]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==60:q['runtime']={}
 elif i==61:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Reproduced 16 rejected text positions and two empty files. Two independent abort processes. 63 mutations rejected. No marker for 1117.')

import subprocess,sys
run=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True)
need(run.returncode!=0 and b'ValueError: silent stderr' in run.stderr,'strict verification unexpectedly passed')
