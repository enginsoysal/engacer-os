from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='4a0f03f6d5c0783599d47fb62e3423577a2bb6486bbc79a3f804da2e6c97ad83','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'crt-stdio':'__stdio_common_vswscanf','core-path':'PathCchCanonicalize'}
 for dll,names in expected.items():
    block=re.search(r'Name: api-ms-win-'+dll+r'-l1-1-0.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='252c6aa603138d32ad55c0adeb0df96ce72aaf7f' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 errors=compare(raw)
 if verbose:print('differences',len(errors),errors[:18])
 need(not errors,'scan result differences')
def compare(raw):
 oracle=read('expected.json')
 results=list(struct.iter_unpack('<ii96s',raw))
 need(len(results)==len(oracle)==113,'length')
 delta=[]
 for i,((r,e,b),(r0,e0,h)) in enumerate(zip(results,oracle)):
    ref=bytes.fromhex(h)
    if i>=76:
        line=(w/'cases.h').read_text(encoding='utf-8').splitlines()[i]
        cap=int(line.split('path(')[1].split(',')[0])
        end=8+2*cap
        need(b[:8]==ref[:8]==b'\xa5'*8 and b[end:]==ref[end:]==b'\xa5'*(96-end),'path guard')
        n=next((k+2 for k in range(8,end,2) if ref[k:k+2]==b'\0\0'),end)
        if b[:n]==ref[:n] and [r,e]==[r0,e0]:continue
    if [r,e,b.hex()]!=[r0,e0,h]:
        dif=[(j,g,h) for j,(g,h) in enumerate(zip(b,bytes.fromhex(h))) if g!=h]
        delta.append((i,r,e,r0,e0,dif[:6]))
 return delta
raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
need([i for i,*_ in compare(raw)]==[36,74,106,111],'semantic differences')
print('Two scan counts and two path return values rejected. All path guards hold.')

