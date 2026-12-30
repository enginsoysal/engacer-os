from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='662233dbd814877247fb5a04944b3a538cdd66c3ce45b5ef3eeac0da462e6a66','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'stdio':'setvbuf _get_stream_buffer_pointers fputs fopen fclose fflush fgetc fread fseek fgetpos','utility':'rand_s'}
 for dll,names in expected.items():
    block=re.search(r'Name: api-ms-win-crt-'+dll+r'-l1-1-0.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='281425d7ba0c5f3c0f3629bdc3689678871ae235' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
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
 phases=x['buffer']
 need(len(phases)==3 and phases[0]['generation']<phases[1]['generation']<phases[2]['generation'],'V6 sequence')
 for i,phase in enumerate(phases):
    tag=struct.pack('<I',i+1)
    target=payload[:[1,14,16][i]]
    need(phase['marker']=='' and phase['payload']==target.hex() and phase['digest']==sha(target),'V6 flush phase')
    need(x['boot1-end']['hashes'][docs+f'stage{i+1}.bin']['sha256']==sha(tag),'V6 marker')
 delta=compare(raw)
 need(not delta,'QEMU record mismatch '+repr(delta))
import subprocess,sys
run=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True,text=True)
need(run.returncode!=0 and run.stderr.strip().endswith('ValueError: V6 flush phase'),run.stderr)
validate(x,log,cpu,True)
for i in range(135):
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
    q['buffer'][i-132]['payload']='AB'
    q['buffer'][i-132]['digest']=sha(bytes.fromhex('AB'))
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('Initial marker check rejected. Empty markers observed at creation. 135 mutations rejected. No 1117 marker.')

