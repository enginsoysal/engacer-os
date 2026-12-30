from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='bcc7673d0b215afb13e4577054c8df41917ee6014331824c71c9c94e4dc07022','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'stdio':'_open_osfhandle setbuf __stdio_common_vfwprintf __stdio_common_vswprintf_s _get_osfhandle _write _close fopen fclose fflush fputc _get_stream_buffer_pointers'}
 for dll,names in expected.items():
    block=re.search(r'Name: api-ms-win-crt-'+dll+r'-l1-1-0.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='90a7a1557ecbc1712c82cc512ee6b9d7bde83297' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 vals=list(struct.unpack('<32i',raw[:128]))
 baseline=[1,1,51,1,77,0,0,6,0,6,-1,9,0,1,1,93,93,93,0,1,0,67,68,35,0,0]+[0]*6
 errors=[('control',i,a,b) for i,(a,b) in enumerate(zip(vals,baseline)) if a!=b]
 rows,content=read('expected.json')
 for file,expected in [('buf',seed),('restart',seed),('utf16',bytes.fromhex(content))]:
    if payload(file)!=expected:errors.append((file,payload(file).hex(),expected.hex()))
 need(len(rows)==36 and len(raw)==4448,'matrix')
 for i,e in enumerate(rows):
    x=128+120*i
    sample=[*struct.unpack_from('<ii',raw,x),raw[x+8:x+120].hex()]
    if sample!=e:errors.append(('format',i,sample[:2],e[:2],sample[2]==e[2]))
 return errors
def gate(q,t,f,verbose=False):
 bad=validate(q,t,f)
 if verbose:print('differences',len(bad),bad[:8])
 need(bad==[('format', 9, [-1, 34], [-1, 0], True), ('format', 10, [-1, 34], [-1, 0], False), ('format', 11, [-1, 34], [4, 0], False), ('format', 18, [-1, 34], [4, 0], True), ('format', 19, [-1, 34], [4, 0], False), ('format', 20, [-1, 34], [4, 0], False)],'unexpected differences')
 raw=bytes.fromhex(q['run']['disk']['hashes'][docs+'report.bin']['hex'])
 for n,h in zip([9,10,11,18,19,20],['0000','000062000000','00006200a9030000']*2):
     b=bytes.fromhex(h)
     need(raw[136+120*n:248+120*n]==bytes([165])*8+b+bytes([165])*(104-len(b)),'actual failed buffer')
gate(x,log,cpu,True)
for i in range(104):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<101:
    path=docs+('report' if i<98 else ['restart','utf16','buf'][i-98])+'.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    k=i*4 if i<26 else 128+120*((i-26)//2)+(16 if i%2 else 0) if i<98 else 2
    raw[k]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==101:q['runtime']={}
 elif i==102:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:gate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Four imports. 36 wide format cases. 104 rejected mutations. No marker for 1117.')

import subprocess,sys
run=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True)
need(run.returncode!=0 and b'ValueError: I/O differences' in run.stderr,'strict verification unexpectedly passed')
