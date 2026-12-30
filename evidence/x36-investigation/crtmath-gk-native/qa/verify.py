from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='6fca168a24eae050b12f4202a7b5f3bb62f48e83c00d89d058ba4efa29604297','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'math':'exp2 expf floorf log1p log1pf logf lrint round roundf','utility':'rand srand'}
 for dll,names in expected.items():
    block=re.search(r'Name: api-ms-win-crt-'+dll+r'-l1-1-0.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='4ab854cd3c598dcb10ed0c758ed8be39ccf15d6b' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 need(not err,'errno')
def compare(raw):
 import math
 c=read('cases.json');expected,rng=read('expected.json')
 measured=list(struct.iter_unpack('<QQ',raw[:864*16]))
 need(list(struct.unpack('<256Q',raw[864*16:]))==rng,'random sequence')
 need(len(measured)==len(expected)==864 and len(c['names'])==9,'matrix')
 bad=[];errors=[];peak=0
 for i,((v,e),(o,r)) in enumerate(zip(measured,expected)):
    z=i//9;n=c['names'][i%9];width=32 if n.endswith('f') else 64
    def fp(b):return struct.unpack('<f' if width==32 else '<d',b.to_bytes(width//8,'little'))[0]
    if e!=r:errors.append((n,z,e,r))
    if n=='lrint':
        if v!=o:bad.append((n,z,v,o))
        continue
    if v>=1<<width:bad.append((n,z,v,o));continue
    a,b=fp(v),fp(o)
    if math.isnan(a) and math.isnan(b):continue
    if v==o:continue
    limit=0 if n in ('round','roundf','floorf') else 4
    if math.isfinite(a) and math.isfinite(b) and a and b and (a<0)==(b<0):
        peak=max(peak,abs(v-o))
        if abs(v-o)<=limit:continue
    bad.append((n,z,a,b))
 return bad,errors,peak
validate(x,log,cpu,True)
for i in range(29):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<26:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[i*8+6 if i<18 else 864*16+(i-18)*32*8]^=64
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==26:q['runtime']={}
 elif i==27:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('11 imports. 864 math and 256 rand results checked. 29 mutations rejected. No marker for 1117.')
