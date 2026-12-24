"""Verify the supplied X17 ISO, host mutation records and original QEMU evidence."""
import argparse,hashlib,subprocess,sys,json
from pathlib import Path
w=Path(__file__).resolve().parent
def read(name):return json.loads((w/name).read_bytes())
def need(condition,reason):
 if not condition:raise ValueError(reason)
p=argparse.ArgumentParser()
p.add_argument('--iso',type=Path,required=True)
a=p.parse_args()
r=read('results.json')
pin=read('qa/pin.json')
with a.iso.open('rb') as f:actual=hashlib.file_digest(f,'sha256').hexdigest()
need(actual==pin['iso']==r['media']['EngacerOS-M14LOCAL.iso']['sha256'],'ISO')
need(pin['build']==r['build_id'],'build')
import runpy,ast
model=runpy.run_path(str(w/'qa/verify.py'))
lines=(w/'host.txt').read_text().splitlines()
need(len(lines)==12,'host checks')
for key,line in zip(['firefox','thunderbird','path','name','extract','late','ordered','none'],lines):
 label,name,values=line.split(' ',2)
 expected=[(int(seq),a,len(v.encode()),hashlib.sha256(v.encode()).hexdigest()) for seq,a,v in model['expected'](key)]
 need(label=='original' and name==key and ast.literal_eval(values)==expected,'argument comparison '+key)
need(lines[8:]==['ignore false none rejected','skip assignment ordered rejected','overwrite capture path rejected','wrong sequence ordered rejected'],'host mutations')
subprocess.run([sys.executable,'-X','utf8','-B',w/'qa/verify.py'],check=True)
print('X17 ISO, build, host controls and saved QEMU observations verified')
