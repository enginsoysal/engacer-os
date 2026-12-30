from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='ceda80f17c570720657dfd97fdbbdc8803f19d1d75bb81cab2622b94567d35e1','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 need('Symbol: CreateProcessW ' in text,'parent imports')
 for bits in (32,64):
    txt=(w/f'vri64/c{bits}.exe.txt').read_text()
    need(('IMAGE_FILE_MACHINE_I386' if bits==32 else 'IMAGE_FILE_MACHINE_AMD64') in txt and 'Symbol: WriteFile ' in txt and 'Symbol: VirtualFree ' in txt and 'Symbol: VirtualAlloc ' in txt,'child imports')
    if bits==64:need('Symbol: VirtualQuery ' in txt and 'Symbol: QueryInterruptTime ' in txt,'AMD64 functions')
 need(native['source']=='be1e1aec73f883c9dd8fdba522d149fa44807bf2' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 parent=record(x,'report.bin')
 live=log[run['start']:run['end']]
 need(live.count('M142_CHILD_EXIT ')==2,'two exits')
 need(parent[32:]==[0]*96,'parent tail')
 for i,size in enumerate((8,4)):
    pid=11+i
    need(parent[16*i:16*i+16]==[0,1,pid,0,1,size*5]+[0]*10,'launch '+str(i))
    need(f'M142_CHILD_EXIT pid=0x{pid:016x} code=0x{size*5:016x}' in live,'actual child exit')
    r=record(x,'d%d.bin'%(i+1))
    need(r[2]!=0 and r[2]%4096==0,'aligned base')
    want=[size,pid,r[2]]+pages+[1,1,pages[16],pages[19],1]+pages[:17]+[zero]*2+pages[19:]+[0,fresh,1,fresh,0,487,pages[20],0,87,0,87,1,1,cleared,1,0,487]+[0]*61
    if size==8:
       for k,off,count,state in [(70,0,21,1),(77,17,2,2),(84,19,2,1),(91,17,4,1),(98,0,21,2)]:
          want[k:k+7]=[48,off*4096,1,count*4096,state*4096,4 if state==1 else 0,0x20000]
       ticks,dt,seq=r[106:109]
       need(140<=ticks<=30000 and abs(ticks-dt/10000)<60 and seq==1,'interrupt time')
       want[106:109]=[ticks,dt,1]
    need(r==want,'ABI '+str(size*8)+' '+str([(j,b,c) for j,(b,c) in enumerate(zip(r,want)) if b!=c]))
def fnv(b):
 h=2166136261
 for v in b:h=((h^v)*16777619)&0xffffffff
 return h
need(sha(seed)==read('vri64/fixtures.json')['challenge'] and len(seed)==128,'challenge')
pages=[fnv(bytes(a^i for a in seed)*32) for i in range(21)]
zero=fnv(bytes(4096));cleared=fnv(bytes(4096*21));fresh=fnv(bytes(a^170 for a in seed)*64)
validate(x,log,cpu,True)
for i in range(387):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<384:
    path=docs+['report.bin','d1.bin','d2.bin'][i//128]
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    j=i%128
    raw[j*4+(3 if j in (106,107) else 0)]^=64 if j in (106,107) else 1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==384:q['runtime']={}
 elif i==385:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Two child reports accepted, 387 negative controls rejected. No 1117 marker.')
