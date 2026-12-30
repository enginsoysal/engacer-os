from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='af8a9f5161378267079fe9bb399a03ea6de48e74d5b6794d30c44f15cfa4f578','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'math':' '.join(read('cases.json')['names'])}
 for dll,names in expected.items():
    block=re.search(r'Name: api-ms-win-crt-'+dll+r'-l1-1-0.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='7ec7c05221e6b4436e8be2c9b02cfc2647015b15' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 return raw
def compare(raw):
 import math
 case=read('cases.json')
 expect=read('expected.json')
 need(len(case['names'])==40 and len(expect)==3200,'test count')
 values=struct.unpack('<6560Q',raw)
 idx=0;bad=[];errors=[];peak=0
 for i,rec in enumerate(expect):
    name=case['names'][i%40];z=i//40
    got=values[idx:idx+len(rec)];idx+=len(rec)
    if got[1]!=rec[1]:errors.append((name,z,got[1],rec[1]))
    for k in (0,2) if len(rec)==3 else (0,):
        v,r=got[k],rec[k]
        if v==r:continue
        if name in ('llround','lrintf','lround','lroundf'):bad.append((name,z,v,r,k));continue
        width=32 if name.endswith('f') and name!='modf' else 64
        if v>=1<<width:bad.append((name,z,v,r,k));continue
        def fp(bits):return struct.unpack('<f' if width==32 else '<d',bits.to_bytes(width//8,'little'))[0]
        a,b=fp(v),fp(r)
        if math.isnan(a) and math.isnan(b):continue
        if name in ('_hypot','_hypotf','acosf','acoshf','asinf','asinhf','atan2f','atanf','atanhf','cbrt','cbrtf','cosf','coshf','exp2f','expm1','hypot','log10f','log2f','sinf','sinhf','tanf','tanhf') and math.isfinite(a) and math.isfinite(b) and a and b and (a<0)==(b<0):
            if abs(v-r)<=4:peak=max(peak,abs(v-r));continue
        bad.append((name,z,v,r,k))
 need(idx==6560,'output length')
 return peak,bad,errors
def gate(q,t,f,verbose=False):
 p,bad,errors=compare(validate(q,t,f))
 if verbose:print('max accepted ULP',p,'value errors',len(bad),bad[:8],'errno differences',len(errors),errors[:8])
 need(not bad and not errors,'math differences')
gate(x,log,cpu,True)
for i in range(85):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<82:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[i*8:i*8+8]=(0x55555555).to_bytes(8,'little')
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==82:q['runtime']={}
 elif i==83:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:gate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('40 imports, 3200 calls and',i+1,'mutations rejected. No marker for 1117.')
