"""Verify the supplied X16 ISO, host mutation records and original QEMU evidence."""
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
need((w/'host.txt').read_text().splitlines()==['original 0','false x86 4','ignore signature 7','allow DLL 5','ignore magic 3','ignore short sections 2'],'negative host evidence')
subprocess.run([sys.executable,'-X','utf8','-B',w/'qa/verify.py'],check=True)
print('X16 ISO, build, host controls and saved QEMU observations verified')
