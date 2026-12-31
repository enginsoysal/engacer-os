from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='bf9df215c0cbebf9bb8a135489042e026cf3e4452efd4da534d6058988314130','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'KERNEL32':'CloseHandle CreateFileW ExitProcess GetLastError WriteFile GetCurrentProcessId GetExitCodeProcess GetModuleFileNameW GetStdHandle WaitForSingleObject SetConsoleTitleW GetConsoleTitleW AttachConsole FreeConsole AllocConsole CreateProcessW GetCommandLineW'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='5c49083f764cbb8354df081cbb8fa956902ed57b' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 words=struct.unpack('<512I',raw)
 second=struct.unpack('<512I',payload('restart'))
 if verbose:print('raw records',words[:30],second[:48])
 def title(s):return [len(s)]+list(map(ord,s))+[0,0x1234]
 def padded(items):return tuple(items+[0]*(511-len(items))+[len(items)])
 a=title('Main'+chr(65+seed[2]%26)+'A\u00f1')
 b=title('User'+chr(65+seed[3]%26)+'B\u03a9')
 child=words[13]
 need(child and child!=10 and second==padded([child,10,1,1]+a+[1,1,1,16,0,5,1,0,87,1,1]+title('OwnOnly')+[1,1]+b),'child output')
 need(words==padded([10,1]+a+[1,child,0,1,63,1,1]+b),'parent output')
 need('child-output-36' in run['worker'],'child label')
validate(x,log,cpu,True)
for i in range(1027):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<1024:
    path=docs+('report.bin' if i<512 else 'restart.bin')
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[(i%512)*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==1024:q['runtime']={}
 elif i==1025:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Detached child console and parent, 1027 mutations rejected. No marker for 1117.')

