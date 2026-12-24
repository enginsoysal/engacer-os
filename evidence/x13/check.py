"""Verify consistency of the published files. Re-run the QEMU tests for independent execution."""
import argparse,hashlib,json,re,subprocess,sys
from pathlib import Path
w=Path(__file__).resolve().parent
def read(name):return json.loads((w/name).read_bytes())
def need(x,name):
    if not x:raise ValueError(name)
def sha(f):
    with f.open('rb') as fp:return hashlib.file_digest(fp,'sha256').hexdigest()
parser=argparse.ArgumentParser()
parser.add_argument('--iso',type=Path,required=True)
args=parser.parse_args()
pin=read('pin.json')
base=read('base/base.json')
need(sha(args.iso)==pin['iso']==base['iso'],'ISO')
record=read('results.json')
need(record['build_id']==pin['build'] and record['media']['EngacerOS-M14LOCAL.iso']['sha256']==pin['iso'],'results')
need(read('qa/baseline/source.json')['pin']['iso']=='56b2476b02d3b66efd5b5b415758d184a050df9602dbfafcde879340bf7923c9','X12 ISO')
for path in ('qa/main','cancel'):
    source=read(path+'/source.json')
    need(source['pin']==pin and source['proof']['source_sha256']==base['disk']==source['proof']['clone_sha256'],path)
logs=list(w.rglob('*.log'))
need(len(logs)>=9,'incomplete logs')
for p in logs:
    text=p.read_text(encoding='utf8',errors='replace')
    build=read('qa/baseline/source.json')['pin']['build'] if 'baseline' in p.parts else pin['build']
    need(build in text and not re.search(r'QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE',text,re.I),p.name)
subprocess.run([sys.executable,'-B',w/'qa/verify.py',w/'qa/main',w/'qa/baseline'],check=True)
need(read('cancel/selected-target.json')['present'] and read('cancel/cancelled-target.json')['cleared'],'cancel target')
need(read('cancel/generic-selected-target.json')['present'] and read('cancel/generic-cancelled-target.json')['cleared'],'manual cancel target')
need((w/'cancel/cancellation.log').read_bytes().count(b'M128_PICKER_CANCELLED')==2,'picker events')
need(read('cancel/before-files.json')==read('cancel/after-files.json'),'cancel writes')
need(12308 in read('cancel/restart-missing-controls.json') and 12308 not in read('cancel/restart-peer-controls.json'),'restart scope')
need('NoSuchExport' in (w/'cancel/missing-export.txt').read_text() and 'App dependency request:' not in (w/'cancel/missing-export.txt').read_text(),'missing export')
for line in (w/'cancel/SHA256SUMS').read_text().splitlines():
    digest,name=line.split('  ',1)
    need(sha(w/'cancel'/name)==digest,name)
print('Verified ISO, base, independent checks and storage monitoring across',len(logs),'logs')

