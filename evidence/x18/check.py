"""Verify the supplied X18 ISO, host mutation records and original QEMU evidence."""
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
need(sum(l.startswith('accepted ') for l in lines)==15,'payload count')
need(set(l.removeprefix('rejected mutation ') for l in lines if l.startswith('rejected mutation '))==set('NoImpersonate flag|unwatched|cancelled review|child|wrong user|replaced job|same size source|stale generation|corrupt readback'.split('|')),'mutations')
for name in ['host.py','host.txt']:
 need(hashlib.sha256((w/name).read_bytes()).hexdigest()==r['host'][name],name)
subprocess.run([sys.executable,'-X','utf8','-B',w/'qa/verify.py'],check=True)
print('X18 ISO, build, host controls and saved QEMU observations verified')
