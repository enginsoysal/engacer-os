from checks import *
import copy
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='b8aa0d6a96575014f1b12616a72dca74e6300cbad3556c5ccd7962a2ea386e7c','original failed-case input changed')
cpu=read('vri64/cpu.json')['records']
def validate(x,log,cpu):
 need(native['source']=='88c2062255dfd6210aec45f3db22612989c70e1f' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
 need(x['runtime']==native['runtime'] and x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk'],'baseline')
 need(not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',log,re.I),'guest health')
 need(len(cpu)>=3 and all(row['cpl']==3 and row['ip']=='0x140001000' and 'DPL=3 CS64' in row['cs'] for row in cpu),'guest-mode entries')
 root='/Applications/Windows/'+case['product']+'/'
 need(x['before']['hashes']['/Users/Owner/Downloads/vriqa.msi']['sha256']==case['sha256'],'MSI')
 need(docs+'report.bin' not in x['before']['files'],'prior report')
 for disk in (x['install-vriqa']['disk'],x['boot1-end']):
    need(root+'product.bin' in disk['hashes'],'registration')
    for f,digest in case['files'].items():need(disk['hashes'][root+f]['sha256']==digest,'changed fixture')
 report(x)
 stop=x['install-vriqa']['end']
 for i,(tag,code,why) in enumerate([('run',0,''),('abortqa',3,''),('terminateqa',3,''),('misroute',1,'api-ms-win-core-version-l1-1-0.dll!GetFileVersionInfoSizeW'),('typo',1,'api-ms-win-crt-convert-l1-1-0.dll!AtoL')]):
    s=x[tag]
    name=('vriqa' if tag=='run' else tag)+'.exe'
    need(s['start']>=stop and s['end']>s['start'],'process order')
    text=log[s['start']:s['end']]
    stop=s['end']
    need(re.findall('M142_ROOT_EXIT pid=0x([0-9a-f]+) code=0x([0-9a-f]+)',text)==[(f'{10+i:016x}',f'{code:016x}')],'exit '+tag)
    need(('M8_JOB_FAILED' if code else 'M8_JOB_DONE')+f' code=0x{code:016x}' in text,'job '+tag)
    need('PE source path: '+root+name in s['worker'],'wrong executable '+tag)
    need(re.findall('Unsupported import: (.*)',s['worker'])==([why] if why else []),'diagnostic '+tag)
validate(x,log,cpu)
for i in range(14):
 q=copy.deepcopy(x);t=log;f=cpu
 if i==13:
    obj=q['run']['disk']['hashes'][docs+'report.bin'];raw=bytearray.fromhex(obj['hex']);raw[4*129]=1;obj['hex']=raw.hex();obj['sha256']=sha(raw);q['boot1-end']['hashes'][docs+'report.bin']=obj
 elif i<6:
    obj=q['run']['disk']['hashes'][docs+'report.bin']
    raw=bytearray.fromhex(obj['hex'])
    raw[4*[36,133,145,148,169,187][i]]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][docs+'report.bin']=obj
 elif i==6:q['misroute']['worker']=''
 elif i==7:q['typo']['worker']=''
 elif i in (8,9):
    pos=q['abortqa' if i==8 else 'terminateqa']['start']
    t=t[:pos]+t[pos:].replace('code=0x0000000000000003','code=0x000000000000005b',1)
 elif i==10:t+=' ERROR_IO_DEVICE 1117'
 elif i==11:f=[]
 elif i==12:q['runtime']={}
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Five AMD64 calls via Windows Apps, 14 scoped static imports, 14 mutations rejected, no 1117 marker.')


