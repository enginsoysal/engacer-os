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
assert manifest['source_commit']=='6046193f117346fd83f69ed40dd2b1815c40c733'
for k,v in manifest['artifacts'].items():
    assert (d/k).stat().st_size==v['size'] and sha(d/k)==v['sha256'],k
for k,v in manifest['source_sha256'].items():assert sha(Path(k))==v,k
pin=dict(iso=sha(d/'EngacerOS-M14LOCAL.iso'),build=manifest['build_id'],commit=manifest['source_commit'])
assert pin['iso']==manifest['artifacts']['EngacerOS-M14LOCAL.iso']['sha256']
print(pin,len(manifest['artifacts']),len(manifest['source_sha256']))
assert git==pin['commit'] and pin['iso']=='12b61e1050da752d45e7e0b3297f7414a6d7a0bd32098b8b63cab83818ff601e'
(w/'pin.json').write_text(json.dumps(pin,indent=2)+'\n')


