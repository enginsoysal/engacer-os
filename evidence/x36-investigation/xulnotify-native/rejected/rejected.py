from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='f1e7178d5f3302ed1490a2b0f55a7e7a5c38d3fdeda333c2e1a0824f9f2786e0','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'ADVAPI32':'RegNotifyChangeKeyValue RegSetKeyValueW RegOpenKeyExW RegCloseKey'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='6a5c4667d9b70805dc4ea7e103d28c830941a32b' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
 need(x['runtime']==native['runtime'] and x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk'],'baseline')
 def timing(line):
    m=re.fullmatch(r'M3_DISPATCH_TSC samples=0x0000000000000100 min=0x([0-9a-f]{16}) p50=0x([0-9a-f]{16}) p95=0x([0-9a-f]{16}) max=0x([0-9a-f]{16})',line)
    return bool(m) and list(m.groups())==sorted(m.groups())
 health='\n'.join(line for line in log.splitlines() if not timing(line))
 need(not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b|M8_JOB_FAILED',health,re.I),'guest health')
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
 oracle=[1,0,0,0,0,5,0,0,50,50]
 oracle+=[0,170,258,0,258,0,258,0,0,0,258]
 oracle+=[0,0,258,0,0]+[0,0,258,0,0]+[0,0,0,0]
 thread=[0,1,1]
 oracle+=thread+[0]+thread+[258,0,0]+[0,258,0,258,0]+thread+[0,1,1]
 oracle+=[0]*(511-len(oracle))+[len(oracle)]
 for j in range(128,131):oracle[j]=words[j] if words[j] else 1
 diff=[(i,a,b) for i,(a,b) in enumerate(zip(oracle,words)) if a!=b]
 if verbose:print('differences',len(diff),diff[:40])
 need(diff==[(25, 0, 258), (26, 0, 170), (30, 0, 258), (31, 0, 170)] and sha(raw)=='eeee7dbf84a061ab12124e5713b313d4e965d6d3005ca23fe24bb1e6a313e709','unexpected differences')
validate(x,log,cpu,True)
for i in range(519):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<512:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    if i in (128,129,130):raw[i*4:i*4+4]=bytes(4)
    else:raw[i*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==512:q['runtime']={}
 elif i==513:t+=' ERROR_IO_DEVICE 1117'
 elif i==515:t+='\nIO error=1117'
 elif i==516:t+='\nIO status=0x0000045d'
 elif i==517:t+='\n'+next(l for l in log.splitlines() if l.startswith('M3_DISPATCH_TSC '))+' error=0x45d'
 elif i==518:t+='\nM3_DISPATCH_TSC samples=0x0000000000000100 min=0x000000000000045d p50=0x0000000000000001 p95=0x0000000000007182 max=0x00000000000d790a'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('registry notifications, 519 mutations rejected. No marker for 1117.')

import subprocess,sys
run=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True)
need(run.returncode!=0 and b'ValueError: registry notification mismatch' in run.stderr,'strict verification unexpectedly passed')
