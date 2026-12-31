from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='22391eadf265dfac25894eee01916a42ef53983419a7ed55ae091d9bfb57b7a1','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'ADVAPI32':'RegSetKeyValueW RegRenameKey RegOpenKeyExW RegQueryValueExW RegCloseKey'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='a2c187d37292d12a405e545be5deacd3bd1bd7ed' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 other=read('vri64/second.json')['records']
 need(other and all(row['cpl']==3 and row['ip']=='0x140001000' and 'DPL=3 CS64' in row['cs'] for row in other),'cold cpu')
 t=(w/'vri64/boot2.log').read_text()
 need('M7_DESKTOP_READY build='+x['build'] in t and not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b|M8_JOB_FAILED',t,re.I),'cold boot health')
 cold=x['reopened']
 need(cold['boot']==2 and 'PE source path: '+root+'vriqa.exe' in cold['worker'] and re.search(r'M142_ROOT_EXIT pid=0x[0-9a-f]+ code=0x0000000000000000',t[cold['start']:cold['end']]),'repeated launch')
 path=docs+'restart.bin'
 need(path not in x['boot2-begin']['files'] and x['boot2-begin']['hashes'][docs+'report.bin']==run['disk']['hashes'][docs+'report.bin'],'cold transition')
 item=cold['disk']['hashes'][path]
 second=bytes.fromhex(item['hex'])
 need(item==x['boot2-end']['hashes'][path] and sha(second)==item['sha256'] and len(second)==item['size'],'cold report')
 errors=[]
 text='Gr\u00fc\u00dfe \u03a9\0'.encode('utf-16le')
 for j,b in enumerate((raw,second)):
    expected=bytearray(1024)
    values=[j]
    if not j:
        values+=[0]*4+[5,0,0,0,0,183,0,2,2,0,51,0,0,64,0,0,0]
        expected[384:435]=seed[7:58];expected[512:576]=seed[16:80]
    values+=[2,2,2,2,0,0,3,51,0,0,0,3,64,0,0,0,3,128,0]
    values.extend([0]*(95-len(values))+[len(values)])
    expected[:384]=struct.pack('<96I',*values)
    expected[640:691]=seed[7:58];expected[768:832]=seed[16:80];expected[896:1024]=seed
    errors.extend((j,i,x,y) for i,(x,y) in enumerate(zip(struct.unpack('<256I',b),struct.unpack('<256I',expected))) if x!=y)
 def rows(d):return {p:r for p,r in d['hashes'].items() if p.startswith(root+'.Engacer/Registry/') and r.get('qa')}
 rr=rows(run['disk'])
 if verbose:print('differences',errors[:40],len(errors),'registry records',len(rr))
 need(not errors,'registry call mismatch')
 need(not rows(x['before']) and sorted(r['qa'] for r in rr.values())==['binary','residual','residual'] and all(rows(x[k])==rr for k in ('boot1-end','boot2-begin','boot2-end')) and rows(cold['disk'])==rr,'registry value evidence')
validate(x,log,cpu,True)
for i in range(516):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<512:
    path=docs+('report.bin' if i<256 else 'restart.bin')
    boot='run' if i<256 else 'reopened'
    obj=q[boot]['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[(i%256)*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    if i<256:q['boot1-end']['hashes'][path]=obj;q['boot2-begin']['hashes'][path]=obj
    else:q['boot2-end']['hashes'][path]=obj
 elif i==512:q['runtime']={}
 elif i==513:t+=' ERROR_IO_DEVICE 1117'
 elif i==514:
    for row in q['boot2-begin']['hashes'].values():row.pop('qa',None)
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Two cold boots, 516 mutations rejected. No marker for 1117.')
