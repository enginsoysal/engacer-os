from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='6c9638b3b7ede88818c45677f37e49cf01ee766fbd7e2da84bef9e62725ebeba','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'KERNEL32':'CloseHandle CreateFileW ExitProcess GetLastError GetVolumeInformationW SetLastError WriteFile'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='f57f0fd8a96d8ddd08604494886d0acb81fd2ed8' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 import zlib
 need(x['volume0']==x['volume1']==x['volume2'],'volume changed')
 hdr,parts,records=map(bytes.fromhex,x['volume0'])
 need(hdr[:8]==b'EFI PART' and struct.unpack_from('<QII',hdr,72)==(2,128,128),'GPT header')
 need(zlib.crc32(parts)==struct.unpack_from('<I',hdr,88)[0],'partition CRC')
 table=[parts[k:k+128] for k in range(0,len(parts),128)]
 matches=[r for r in table if r[56:].decode('utf-16le').rstrip(chr(0))=='Engine Data']
 need(len(matches)==1,'partition count')
 serial=struct.unpack_from('<I',matches[0],16)[0]
 need(serial!=0,'zero serial')
 count=0
 for rec in (records[:512],records[512:]):
    if rec[:8]!=b'ENGINEI6':continue
    count+=1
    need(zlib.crc32(rec[:508])==struct.unpack_from('<I',rec,508)[0] and rec[24:56].decode()==x['build'] and struct.unpack_from('<I',rec,56)[0]==serial,'record')
 need(count==x['development_record_count'] and count>0,'missing record')
 errors=[]
 for j,b in enumerate((raw,second)):
    values=[j]+[1,0,0,serial,3,63,0,86,54,0]*3+[0,15,0,0,234,0,0,234,0,1,serial,1]
    values.extend([0]*(511-len(values))+[len(values)])
    errors.extend((j,i,x,y) for i,(x,y) in enumerate(zip(struct.unpack('<512I',b),values)) if x!=y)
 if verbose:print('serial',hex(serial),'differences',errors[:40],len(errors))
 need(not errors,'volume mismatch')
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
    q['volume1']=[]
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Two cold boots, 1028 mutations rejected. No marker for 1117.')
