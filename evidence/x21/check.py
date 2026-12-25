"""Verify the supplied X21 ISO, host mutation records and original QEMU evidence."""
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
need(pin['commit']==r['commit'],'commit')
lines=(w/'host.txt').read_text().splitlines()
need('128 simulated i386 and 128 x64 dispatches matched' in lines,'dispatches')
need('entry, stack, command, identity, missing parent, two map and four write errors checked' in lines,'errors')
need([int(l.split()[1]) for l in lines if l.startswith('detected ')]==list(range(1,12)),'mutations')

for name in ['host.py','host.txt']:
 need(hashlib.sha256((w/name).read_bytes()).hexdigest()==r['host'][name],name)
subprocess.run([sys.executable,'-X','utf8','-B',w/'qa/verify.py'],check=True)
subprocess.run([sys.executable,'-B',w/'stack/verify.py'],check=True)
print('X21 ISO, build, host controls and saved QEMU observations verified')
