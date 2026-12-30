from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
contracts={'core-psapi-l1-1-0':'K32EnumProcessModules','core-realtime-l1-1-0':'QueryUnbiasedInterruptTime','core-realtime-l1-1-1':'QueryUnbiasedInterruptTimePrecise'}
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 need({m[1]:m[2] for m in re.finditer(r'Name: api-ms-win-(\S+)\.dll\n[^}]*?Symbol: (\w+) ',text)}==contracts,'contracts')
 need('Name: tag' in (w/'vri64/myqa.dll.txt').read_text(),'DLL export')
 need(native['source']=='6b0083514907b3d291af4fcb0df3819228bd8952' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 q=struct.unpack('<128Q',raw)
 exe,dll=q[0],q[2]
 need(exe==int(re.search('ImageBase: (0x[0-9a-fA-F]+)',text)[1],16) and dll and exe!=dll and q[1]==10,'real handles')
 need(q[5]==1 and q[6]==0,'unload')
 for i,t in enumerate([0x6370+seed[7],0x4304+seed[29]]):need(q[3+i]==(t^0xd7864267)+seed[t%128],'DLL response')
 for idx,n,modules,err in [(8,8,[],0),(16,8,[exe],0),(24,16,[exe],0),(32,16,[exe,dll],0),(40,16,[],0),(48,8,[exe],0),(56,0,[],6),(64,0,[],50),(72,0,[],998),(80,0,[],998)]:
    expect=[int(not err),err,12345678 if err else n]+modules+[0x1234]*(4-len(modules))
    need(list(q[idx:idx+7])==expect,f'modules {idx}: {q[idx:idx+7]} vs {expect}')
 need(q[88:92]==(0,87,998,1) and q[92]>0,'time validation')
 need(q[93:95]==(110+seed[1]%33,260+seed[2]%65),'sleep durations')
 for idx in (96,102,108):
    need(q[idx+1]==q[idx+4]==1 and q[idx+2]>0 and q[idx+3]>0,'timers')
    need(q[idx+2]%10000==0 and 0<=q[idx+2]/10000-q[idx]<100,'ms sample')
    need(0<=q[idx+5]*1000/q[92]-q[idx+3]/10000<100,'HPET units')
 for j,i in enumerate((96,102)):
    elapsed=[q[i+6]-q[i],(q[i+8]-q[i+2])/10000,(q[i+9]-q[i+3])/10000,(q[i+11]-q[i+5])*1000/q[92]]
    if verbose:print('requested ms',q[93+j],'elapsed ms tick/coarse/precise/QPC',elapsed)
    need(all(q[93+j]-5<=x<=q[93+j]+350 for x in elapsed) and max(elapsed)-min(elapsed)<100,'timing')
 need(q[114]>1 and q[115]>0 and q[116]==0,'precise advances monotonically with sub-ms samples')
 if verbose:print('precise increments, sub-ms samples, reversals',q[114:117])
validate(x,log,cpu,True)
for i in [3,5,10,26,28,36,43,51,57,65,73,81,98,105,115,128,129,130]:
 q=copy.deepcopy(x);t=log;f=cpu
 if i<128:
    obj=q['run']['disk']['hashes'][docs+'report.bin']
    raw=bytearray.fromhex(obj['hex'])
    raw[i*8:i*8+8]=(0 if any(raw[i*8:i*8+8]) else 1).to_bytes(8,'little')
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][docs+'report.bin']=obj
 elif i==128:q['runtime']={}
 elif i==129:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Three static contracts exercised. 18 mutations rejected. No 1117 marker.')

