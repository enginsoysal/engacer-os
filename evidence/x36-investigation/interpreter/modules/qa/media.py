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
assert manifest['source_commit']=='e54a5e430a047311fd659231b88c86632b0bee1c'
for k,v in manifest['artifacts'].items():
    assert (d/k).stat().st_size==v['size'] and sha(d/k)==v['sha256'],k
for k,v in manifest['source_sha256'].items():assert sha(Path(k))==v,k
pin=dict(iso=sha(d/'EngacerOS-M14LOCAL.iso'),build=manifest['build_id'],commit=manifest['source_commit'])
assert pin['iso']==manifest['artifacts']['EngacerOS-M14LOCAL.iso']['sha256']
print(pin,len(manifest['artifacts']),len(manifest['source_sha256']))
assert pin['iso']=='094d2827d9e2c3f53cf40e832f94bcda8201a1a128ca66b000d889f9e82e5928' and pin['build']=='1882a2ed05b8f27211d8ab9bdc65c82e'
