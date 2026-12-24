"""Verify the supplied X14 ISO and the saved QEMU evidence, offline."""
from pathlib import Path
import argparse,hashlib,subprocess,sys,json,re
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
need(record['build_id']==pin['build'] and record['media']['EngacerOS-M14LOCAL.iso']['sha256']==pin['iso'],'manifest')
pattern=r'QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE'
logs=[f for f in w.rglob('*.log') if 'regression' not in f.parts]
need(len(logs)>=10,'missing boot logs')
for p in logs:
 text=p.read_text(encoding='utf8',errors='replace')
 need(pin['build'] in text and not re.search(pattern,text,re.I),p.relative_to(w))
for folder in ['editor','archive','drag']:
 root=w/folder
 source=read(folder+'/source.json')
 need(source['pin']==pin and source['proof']['source_sha256']==base['disk']==source['proof']['clone_sha256'],folder+'/source')
 subprocess.run([sys.executable,'-X','utf8','-B',root/'verify.py',*([root] if folder=='archive' else [])],check=True)
need(sorted(read('drag/results.json')['cases'])==[[m,a] for m in ['archive','plain'] for a in ['cancel','drop']],'incomplete drag matrix')
pilot=read('regression/pilot-pin.json')
need(pilot!=pin,'historical failure mislabeled')
for f in ['onezip','oneplain']:
 old=(w/'regression'/f/'serial.txt').read_text(encoding='utf8',errors='replace')
 need(pilot['build'] in old and 'M8_JOB_FAILED' in old and not re.search(pattern,old,re.I),'pre-fix '+f)
print('Verified ISO, disk origin and three independent checks across',len(logs),'logs')

