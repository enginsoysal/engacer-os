from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='77e82c404e7e16714378e58e588a6b9a81834885f78bc02284a95ea185d8d7dd','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'stdio':'ferror putchar puts rewind _isatty _mktemp_s _wmktemp_s fopen fclose fgetc fputc feof ftell _fileno'}
 for dll,names in expected.items():
    block=re.search(r'Name: api-ms-win-crt-'+dll+r'-l1-1-0.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='6d9b01d5c19e427e3c9acfd5539ea3e56ca2cecd' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 measured=list(struct.unpack('<512i',raw))
 errors=[]
 expected=read('expected.json')
 need(len(expected)==55,'oracle')
 for i,e in enumerate(expected):
    if measured[i]!=e:errors.append((i,measured[i],e))
 if measured[55]==0:errors.append((55,0,'console'))
 if measured[56:63]!=[126,1,1,1,0,1,47]:errors.append((56,measured[56:63]))
 if payload('restart')!=b'~XUL-pipe\r\n':errors.append(('pipe',payload('restart')))
 if '~XUL-console' not in run['worker']:errors.append(('console output',))
 for j,prefix in enumerate(['byte','wide']):
    paths=[]
    for k in range(2):
        start=128+128*j+64*k
        name=''.join(chr(c) for c in measured[start:start+64] if c)
        need(name.startswith('C:\\Users\\Owner\\Documents\\'+prefix) and re.fullmatch('[a-zA-Z0-9]{6}',name[-6:]),'temp name')
        paths.append(name[2:].replace('\\','/'))
    need(paths[0]!=paths[1],'distinct')
    for disk in (run['disk'],x['boot1-end']):
        need(paths[1] not in disk['files'] and disk['hashes'][paths[0]]['sha256']==sha(seed),'real reservation')
 need(payload('challenge')==seed,'source')
 return errors
def gate(q,t,f,verbose=False):
 bad=validate(q,t,f)
 if verbose:print('differences',len(bad),bad[:20])
 need(not bad,'stdio differences')
gate(x,log,cpu,True)
for i in range(71):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<68:
    path=docs+('report.bin' if i<67 else 'restart.bin')
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    k=i*4 if i<63 else 4*(128+(i-63)*64) if i<67 else 3
    if i==55:raw[k:k+4]=bytes(4)
    else:raw[k]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==68:q['runtime']={}
 elif i==69:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:gate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('7 new imports and',i+1,'mutations rejected. No marker for 1117.')
