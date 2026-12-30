from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='c17af13b4afe274b4106aed32d5aed5ea2a40139cb0ee2162df3a03a5832399b','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'math':'acos acosh asin asinh atan atan2 atanh cos cosh exp fmod log log2 sin sinh sqrt sqrtf tan tanh trunc'}
 for dll,names in expected.items():
    block=re.search(r'Name: api-ms-win-crt-'+dll+r'-l1-1-0.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='fee7a056c8e57711ebd2592004d7ed15cdb5975e' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 obj=run['disk']['hashes'][docs+'report.bin']
 raw=bytes.fromhex(obj['hex'])
 need(obj['sha256']==sha(raw) and obj==x['boot1-end']['hashes'][docs+'report.bin'],'report byte integrity')
 bad,err,peak=compare(raw)
 if verbose:print('max ULP',peak,'value errors',len(bad),bad[:10],'errno differences',len(err),err[:8])
 need(not bad,'numeric results')
 need(err==[('exp',i,34,0) for i in (16,18,20,31,60)],'specific underflow errno differences')
def compare(raw):
 import math
 c=read('cases.json');expected=read('expected.json')
 measured=list(struct.iter_unpack('<QQ',raw))
 need(len(measured)==len(expected)==1280 and len(c['names'])==20,'matrix')
 bad=[];errors=[];peak=0
 for i,((v,e),(o,r)) in enumerate(zip(measured,expected)):
    z=i//20;n=c['names'][i%20];width=32 if n=='sqrtf' else 64
    def fp(b):return struct.unpack('<f' if width==32 else '<d',b.to_bytes(width//8,'little'))[0]
    if e!=r:errors.append((n,z,e,r))
    if v>=1<<width:bad.append((n,z,v,o));continue
    a,b=fp(v),fp(o)
    if math.isnan(a) and math.isnan(b):continue
    if v==o:continue
    limit=0 if n in ('trunc','sqrt','sqrtf','fmod') else 4
    if math.isfinite(a) and math.isfinite(b) and a and b and (a<0)==(b<0):
        peak=max(peak,abs(v-o))
        if abs(v-o)<=limit:continue
    bad.append((n,z,a,b))
 return bad,errors,peak
validate(x,log,cpu,True)
for i in range(48):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<40:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[i*8+6]^=64
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==40:q['runtime']={}
 elif i==41:t+=' ERROR_IO_DEVICE 1117'
 elif i==42:f=[]
 else:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    k=(16,18,20,31,60)[i-43]
    raw[(20*k+9)*16+8]=0
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('20 imports. 1280 results checked. 48 mutations rejected. No marker for 1117.')

import subprocess,sys
p=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True,text=True)
need(p.returncode and 'ValueError: errno' in p.stderr,'original verifier did not reject')
print('Rejected on five underflow errno mismatches.')
