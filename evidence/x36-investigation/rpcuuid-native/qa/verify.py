from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='8d2d157618972189d618e00d9c067c07994ad003b6071c286648d38bfd0394a2','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 block=re.search(r'Name: RPCRT4.dll\n([^}]+)',text)
 need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted('UuidToStringA UuidToStringW UuidFromStringA UuidFromStringW RpcStringFreeA RpcStringFreeW'.split()),'static imports')
 need(native['source']=='275fba8640d8365c06456839f84baaf668830a2e' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 statuses,strings=read('expected.json')
 expect=[1]*24
 for v in strings:
    expect.extend([0,0,1]+[ord(c) for c in v+'\0' for _ in range(2)]+[0,0,1])
 for k in range(19):
    rc,val=statuses[str(k)]
    expect.extend(([rc]+[165]*4+list(bytes.fromhex(val) if val else bytes(16))+[165]*4)*2)
 actual=struct.unpack('<1774I',raw)
 diff=[(k,v,e) for k,(v,e) in enumerate(zip(actual,expect)) if v!=e]
 need(len(expect)==1774 and not diff,repr(diff[:18]))
validate(x,log,cpu)
positions=list(range(24))+[24+80*i+j for i in range(10) for j in (0,1,3,4,75,76,77,78,79)]+[824+25*i+j for i in range(38) for j in (0,4,12,24)]
for i in range(len(positions)+3):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<len(positions):
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[4*positions[i]]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==len(positions):q['runtime']={}
 elif i==len(positions)+1:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Six UUID functions,',len(positions)+3,'mutations rejected. No marker for 1117.')
