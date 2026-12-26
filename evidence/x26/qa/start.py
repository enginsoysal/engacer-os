from pathlib import Path
import json,sys,subprocess,hashlib,time
w=Path(__file__).resolve().parent
def sha(f):
    with f.open('rb') as fp:return hashlib.file_digest(fp,'sha256').hexdigest()
if not __debug__:raise RuntimeError('No -O')
d=Path('dist')
manifest=json.loads((d/'m14local-build-manifest.json').read_bytes())
git=subprocess.check_output(['git','rev-parse','HEAD'],text=True).strip()
print(git,manifest['source_commit'],manifest['build_id'])
assert manifest['source_commit']==git=='02063d77567bf67a1d33ad22e2634dbd11db9d7f'
for k,v in manifest['artifacts'].items():
    assert (d/k).stat().st_size==v['size'] and sha(d/k)==v['sha256'],k
for k,v in manifest['source_sha256'].items():assert sha(Path(k))==v,k
pin=dict(iso=sha(d/'EngacerOS-M14LOCAL.iso'),build=manifest['build_id'],commit=git)
assert pin['iso']==manifest['artifacts']['EngacerOS-M14LOCAL.iso']['sha256']
print(pin,len(manifest['artifacts']),len(manifest['source_sha256']))
(w/'pin.json').write_text(json.dumps(pin,indent=2)+'\n')
for script in ('fixtures.py','base.py','trial.py'):
    subprocess.run([sys.executable,'-u','-B',w/script],check=True)












