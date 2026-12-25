from pathlib import Path
import json,subprocess,hashlib
if not __debug__:raise RuntimeError('No -O')
w=Path(__file__).resolve().parent
def sha(f):
    with f.open('rb') as fp:return hashlib.file_digest(fp,'sha256').hexdigest()
d=Path('dist')
manifest=json.loads((d/'m14local-build-manifest.json').read_bytes())
git=subprocess.check_output(['git','rev-parse','HEAD'],text=True).strip()
print(git,manifest['source_commit'],manifest['build_id'])
assert manifest['source_commit']==git=='051c1e2beed28d38a24976b1d0a84a1f467805d4'
assert manifest['build_id']=='16bbc82f5821ee37797fa7c3d5f2b244'
for k,v in manifest['artifacts'].items():
    assert (d/k).stat().st_size==v['size'] and sha(d/k)==v['sha256'],k
for k,v in manifest['source_sha256'].items():assert sha(Path(k))==v,k
pin=dict(iso=sha(d/'EngacerOS-M14LOCAL.iso'),build=manifest['build_id'],commit=git)
assert pin['iso']==manifest['artifacts']['EngacerOS-M14LOCAL.iso']['sha256']
print(pin,len(manifest['artifacts']),len(manifest['source_sha256']))
assert pin==json.loads((w/'pin.json').read_bytes())
