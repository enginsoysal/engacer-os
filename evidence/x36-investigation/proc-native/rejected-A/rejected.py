from pathlib import Path
import subprocess,sys
from PIL import Image
import pixels
w=Path(__file__).parent
acceptance=w/'verify.py'
original=subprocess.run([sys.executable,'-B',acceptance],capture_output=True,text=True)
if not original.returncode or 'ValueError: guest health' not in original.stderr:raise ValueError('did not reproduce strict rejection')
exec(acceptance.read_text(encoding="utf-8-sig").split("for k in ['prc32','prc64']:")[0])
validate('prc32')
x=read('prc64/observation.json')
key='prc64'
log=(w/key/'boot1.log').read_text()
need(x['build']==stamp['build'] and 'ENGINE_OS_KERNEL_ENTRY build='+stamp['build'] in log,'build')
need(x['runtime']==stamp['runtime'] and len(x['runtime'])==3,'runtime')
need(x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk'],'clone')
need(not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',log,re.I),'guest health')
need(len(re.findall('M8_JOB_FAILED code=0x0000000000000001',log))==2,'failed attempts')
need(len(re.findall('M142_ROOT_EXIT pid=0x[0-9a-f]+ code=0x0000000000000001',log))==2,'process failures')
cpu(key,x)
for tag in ['run','fresh']:
    data=x[tag]
    need('Unsupported control message: msctls_progress32 message=32809' in data['worker'],'private message failure')
    need('1117' not in data['worker']+data['app']['notice'],'1117')
    need('/Users/Owner/Documents/report.bin' not in data['disk']['hashes'],'unexpected report')
    captures=[]
    for rec in data['frames']:
        p=w/key/rec['name']
        need(sha(p.read_bytes())==rec['sha256'],'QMP capture provenance')
        with Image.open(p) as frame:captures.append(frame.convert('RGB').crop((167,154,579,369)))
    need(any(pixels.bar(f,positions(0)[0]) for f in captures),'missing initial forwarded progress')
    print(tag,'x64 callback entered, first progress frame visible, private message rejected, process exited 1')
print('REJECTED. The first attempt produced no report, so both executions took the first-run input branch.')

