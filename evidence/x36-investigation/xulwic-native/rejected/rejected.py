from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='4433b6ef1fb0182a39ae165709ce15001b31d376ecefb2787e4b6e59d4f4600d','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'WINDOWSCODECS':'WICConvertBitmapSource'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='a50c944251a606504c0dfa883d440c5108ec907c' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
 need(x['runtime']==native['runtime'] and x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk'],'baseline')
 need(not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b|M8_JOB_FAILED',log,re.I),'guest health')
 need(len(cpu)>=1 and all(row['cpl']==3 and row['ip']=='0x140001ae0' and 'DPL=3 CS64' in row['cs'] for row in cpu),'guest-mode entry')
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
 words=list(struct.unpack('<4096I',raw))
 oracle=read('expected.json')
 need(len(oracle)==4096 and oracle[-1]==858,'reference count')
 errors=[(i,hex(j),hex(k)) for i,(j,k) in enumerate(zip(words,oracle)) if j!=k]
 if verbose:print('differences',len(errors),errors[:20])
 need(errors==[(346, '0xe3', '0xe2'), (349, '0x27', '0x26'), (366, '0xc7', '0xc6'), (367, '0x91', '0x90'), (369, '0x5d', '0x5c'), (371, '0x9b', '0x9a'), (385, '0x85', '0x84'), (386, '0xab', '0xaa'), (387, '0xc5', '0xc4'), (389, '0x93', '0x92'), (391, '0xd1', '0xd0'), (401, '0xb9', '0xb8'), (402, '0x8f', '0x8e'), (403, '0xf9', '0xf8'), (408, '0xc7', '0xc6'), (409, '0x91', '0x90'), (411, '0x5d', '0x5c'), (413, '0x9b', '0x9a'), (422, '0x93', '0x92'), (424, '0xd1', '0xd0'), (748, '0x1', '0x0')] and sha(raw)=='e7deb7a8caf6336e74a4dcf84ca5374483e33edd9b567ea429e9a0cc7ec81b3f','unexpected differences')
validate(x,log,cpu,True)
for i in range(862):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<859:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[(i if i<858 else 4095)*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==859:q['runtime']={}
 elif i==860:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('858 WIC observations, 862 mutations rejected. No marker for 1117.')

import subprocess,sys
run=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True)
need(run.returncode!=0 and b'ValueError: pixel conversion differences' in run.stderr,'strict verification unexpectedly passed')
