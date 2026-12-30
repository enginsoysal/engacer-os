from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='d5d8518022950eddb7240e7ab273ddbc3e2f150743422fbec1f520a6328f6240','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'stdio':'__acrt_iob_func fread fwrite fseek _fseeki64 fgetpos fsetpos ungetc ungetwc fputwc fgetwc fopen fclose _fileno'}
 for dll,names in expected.items():
    block=re.search(r'Name: api-ms-win-crt-'+dll+r'-l1-1-0.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='94d8a6c3bfb1c1ecd0a06ae50632d0727947e8c5' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 need(docs+'restart.bin' not in x['before']['files'],'prior file')
 for snap in [run['disk'],x['boot1-end']]:
    obj=snap['hashes'][docs+'restart.bin']
    need(obj['hex']==payload.hex() and obj['sha256']==sha(payload) and obj['size']==len(payload),'disk bytes')
    obj=snap['hashes'][docs+'QAwide.bin']
    need(docs+'QAwide.bin' not in x['before']['files'] and obj['hex']==wide.hex() and obj['sha256']==sha(wide) and obj['size']==len(wide),'UTF16 bytes')
 delta=compare(raw)
 need(not delta,'QEMU record mismatch '+repr(delta))
validate(x,log,cpu,True)
for i in range(133):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<128:
    obj=q['run']['disk']['hashes'][docs+'report.bin']
    raw=bytearray.fromhex(obj['hex'])
    raw[i*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][docs+'report.bin']=obj
 elif i==128:q['runtime']={}
 elif i==129:t+=' ERROR_IO_DEVICE 1117'
 elif i==130:f=[]
 elif i==131:
    bad=payload[:-1]+bytes([1^payload[-1]])
    for disk in (q['run']['disk'],q['boot1-end']):
       obj=disk['hashes'][docs+'restart.bin'];obj['hex']=bad.hex();obj['sha256']=sha(bad)
 else:
    bad=wide[::-1]
    for disk in (q['run']['disk'],q['boot1-end']):
       obj=disk['hashes'][docs+'QAwide.bin'];obj['hex']=bad.hex();obj['sha256']=sha(bad)
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('11 new imports + 3 supporting imports. 133 mutations rejected. No 1117 marker.')

