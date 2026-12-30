from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='5e7b70052c6957ff02e37071e80af0bc38d48f61451cf1bff9f241e8d4d419b3','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 ords=read('ordinals.json')
 need(ords['wsock32']['exports']['12']=='ioctlsocket' and ords['wsock32']['exports']['10']=='inet_addr' and ords['ws2_32']['exports']=={'10':'ioctlsocket'} and len(ords['wsock32']['exports'])==29,'Windows host reference')
 pe=read('wsock32-mapped.json')
 need(pe['runtime']==native['runtime']['/System/Windows/runtime8.elf'],'mapped DLL')
 declared={int(k):v for k,v in ords['wsock32']['exports'].items()}
 symbols={k['ordinal']:k['name'] for k in pe['exports']}
 need(all(symbols.get(n)==v for n,v in declared.items()),'required exports')
 for dll in ['WSOCK32','WS2_32']:
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall(r'Symbol:  \((\d+)\)',block[1]))==sorted(ords[dll.lower()]['exports']),'static ordinals '+dll)
 need(native['source']=='0b5e26c1a04705abee38ca33908d85467b82bec7' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 path=docs+'report.bin'
 obj=run['disk']['hashes'][path]
 raw=bytes.fromhex(obj['hex'])
 need(obj==x['boot1-end']['hashes'][path] and sha(raw)==obj['sha256'],'integrity')
 out=list(struct.unpack('<128I',raw))
 neg=0xffffffff
 expected=[1,10093,0,0x02020202,0x1325789a,3425,1,0,1,neg,10014,0x0100007f,1,1,1,6,1,1,11004,0x5412,0x1254,0xcdab3412,0x1234abcd,1]
 expected+=[0,0,1,0,0,1,1,0,1,0,1,0,0,neg,10035,neg,10035,0,out[42],0]
 expected+=[107,1,1,1,0,0,neg,10058,23,84,0,1,0,21,21,0,0,0,0,neg,10038,0,neg,10093]
 need(len(expected)==68,'test table')
 need(45<=out[42]<=5000,'elapsed '+str(out[42]))
 if verbose:print('guest elapsed ms',out[42])
 need(out[:68]==expected,repr([(j,a,b) for j,(a,b) in enumerate(zip(out,expected)) if a!=b]))
 need(sha(seed)==read('vri64/fixtures.json')['challenge'] and raw[272:400]==seed and not any(raw[400:]),'payload/guard')
validate(x,log,cpu,True)
for i in range(131):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<128:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[i*4]^=1
    if i==42:raw[168:172]=bytes(4)
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==128:q['runtime']={}
 elif i==129:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('30 ordinal imports. 131 mutations rejected. No 1117 marker.')
