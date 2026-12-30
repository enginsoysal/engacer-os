from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='6047022d38a9e0baa371af2bb68eaf3c5c9a87e28ba7f6a1a7e2a38b79475809','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'CFGMGR32':'CM_Get_Device_IDW CM_Register_Notification CM_Unregister_Notification CM_Locate_DevNodeW'}
 for dll,names in expected.items():
    block=re.search(r'Name: '+dll+r'.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='cd48d5bfac9375e5ede1c6a1f347bd6e30deea62' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 words=struct.unpack_from('<10I',raw)
 if verbose:print('registration, removal, stale, absent, main and counts',words)
 need(len(raw)==7712,'report size')
 need(len(run['usb'])==4,'two entire plug cycles')
 need(words[:7]==(0,0,0,0,31,31,13) and words[7] and words[8:]==(3,6),'listener state')
 def decode(b):
    return b.decode('utf-16le',errors='strict').split(chr(0))[0]
 def rec(k,i):
    block=raw[928+k*8*424+i*424:928+k*8*424+(i+1)*424]
    act,valid,size,kind,tid,res=struct.unpack_from('<6I',block)
    name=decode(block[24:])
    if verbose:print('notification',k,i,act,tid,size,name)
    need(act==7+i%3 and valid==1 and kind==2 and res==0 and tid and tid!=words[7] and name and size>=8+len(name.encode('utf-16le'))+2,'notification fields')
    return tid,name
 allrows=[[rec(i,j) for j in range(count)] for i,count in enumerate(words[8:])]
 need(allrows[0][0][0]!=allrows[1][0][0],'independent workers')
 for k in range(2):
    block=raw[40+k*444:40+(k+1)*444]
    found,node,rc,tiny,guard,gone,idgone,ready=struct.unpack_from('<8I',block)
    name=decode(block[32:432])
    if verbose:print('devnode',node,name,found,rc,tiny,guard,gone,idgone,ready)
    need(found==rc==0 and node!=0 and ready==2 and tiny==26 and guard==1 and gone==idgone==13,'locate, roundtrip, gone')
    need(name and all(n==name for t,n in allrows[1][3*k:3*k+3]),'roundtrip')
    if not k:need(all(n==name for t,n in allrows[0]),'same event id for both listeners')
    need(block[432:444]==name[:4].encode('utf-16le')+struct.pack('<HH',0x1234,0xfedc),'short output')
 for i,e in enumerate(run['usb']):
    stem=docs+'phase'+str(i)
    need(stem+'.bin' not in x['before']['files'] and payload('phase'+str(i))==seed[i:i+11]==bytes.fromhex(e['proof']),'guest synchronization')
    add=i%2==0
    need(e['phase']==i and e['action']==('device_add' if add else 'device_del') and e['args']['id']=='probe'+str(i//2),'QMP action')
    if add:need(e['args']['driver']=='usb-mouse' and e['args']['bus']=='xhci.0','bus')
    need(run['start']<e['start']<=run['end'],'event range')
    attachment=e['after'] if add else e['before']
    detached=e['before'] if add else e['after']
    hid=re.search(r'Port (\d+), [^\n]*QEMU USB Mouse, ID: '+e['args']['id']+r'\b',attachment)
    need(hid and e['args']['id'] not in detached,'QMP port')
    logical=hid[1]
    need(allrows[1][3*(i//2)][1].endswith('-'+logical),'notification to port match')
    usb_event='M45_USB_'+('CONNECTED' if add else 'DISCONNECTED')+' port=0x%016x'%(int(logical)+4)
    end=run['usb'][i+1]['start'] if i<3 else run['end']
    need(usb_event in log[e['start']:end],'native xhci port')
    need(len(e['after'].strip().splitlines())-len(e['before'].strip().splitlines())==(1 if add else -1),'QMP USB count')
validate(x,log,cpu,True)
fields=[0,4,8,12,16,20,24,32,36]+[40+444*k+i*4 for k in range(2) for i in [0,2,3,4,5,6,7,8,108]]+[928+k*8*424+j*424+i*4 for k in range(2) for j in range((3,6)[k]) for i in [0,1,3,5,6]]
for i in range(len(fields)+9):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<len(fields):
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[fields[i]]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==len(fields):q['runtime']={}
 elif i==len(fields)+1:t+=' ERROR_IO_DEVICE 1117'
 elif i==len(fields)+2:f=[]
 elif i==len(fields)+7:t=t.replace('M45_USB_CONNECTED','M45_USB_BAD_PORT')
 elif i==len(fields)+8:
    z=q['run']['usb'][0]
    z['after']=z['after'].replace('Port 3,','Port 8,')
 else:
    rec=q['run']['usb'][i-len(fields)-3]
    rec['after']=rec['before']
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Two xHCI hotplugs and removals, nine events. Rejected mutations',len(fields)+9,'No marker for 1117.')

