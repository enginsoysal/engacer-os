from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='4871a94059b30e2677ae8ba6ca39e9c859eacffe656f8d26630aed8daf18d5db','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'ADVAPI32':'RegSetValueExW RegCreateKeyTransactedW RegOpenKeyExW RegQueryValueExW RegCloseKey','KTMW32':'CreateTransaction CommitTransaction RollbackTransaction'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='2bdef8a5efd0a8367ac72b6fcfa7d2ba07b35f06' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
    expected=bytearray(2048)
    values=[j]
    def data(i,off):
        length=128-7*i
        expected[off*4:off*4+length]=seed[i*7:]
        expected[off*4+128:off*4+132]=seed[4*i:4*i+4]
        return [0,3,length,0,4,4]
    if not j:
        for index,keys in enumerate([[0,1],[2],[3]]):
            values+=[1]
            for i in keys:
                values+=[0,1,0,0]+data(i,128+40*i)+[2,0,2]
            if index!=2:values+=[1]
            values+=[1]
    for i in [0,1]:values+=[0]+data(i,320+40*i)+[0]
    values+=[2,2]
    values.extend([0]*(127-len(values))+[len(values)])
    expected[:512]=struct.pack('<128I',*values)
    errors.extend((j,i,x,y) for i,(x,y) in enumerate(zip(struct.unpack('<512I',b),struct.unpack('<512I',expected))) if x!=y)
 def rows(d):return {p:r for p,r in d['hashes'].items() if p.startswith(root+'.Engacer/Registry/') and r.get('qa')}
 rr=rows(run['disk'])
 if verbose:print('differences',errors[:40],len(errors),'registry records',len(rr))
 need(not errors,'registry call mismatch')
 need(not rows(x['before']) and sorted(r['qa'] for r in rr.values())==['binary','second'] and all(rows(x[k])==rr for k in ('boot1-end','boot2-begin','boot2-end')) and rows(cold['disk'])==rr,'registry value evidence')
validate(x,log,cpu,True)
for i in range(1028):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<1024:
    path=docs+('report.bin' if i<512 else 'restart.bin')
    boot='run' if i<512 else 'reopened'
    obj=q[boot]['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[(i%512)*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    if i<512:q['boot1-end']['hashes'][path]=obj;q['boot2-begin']['hashes'][path]=obj
    else:q['boot2-end']['hashes'][path]=obj
 elif i==1024:q['runtime']={}
 elif i==1025:t+=' ERROR_IO_DEVICE 1117'
 elif i==1026:
    for row in q['boot2-begin']['hashes'].values():row.pop('qa',None)
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Two cold boots, 1028 mutations rejected. No marker for 1117.')
