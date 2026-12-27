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
assert manifest['source_commit']==git=='e54a5e430a047311fd659231b88c86632b0bee1c'
for k,v in manifest['artifacts'].items():
    assert (d/k).stat().st_size==v['size'] and sha(d/k)==v['sha256'],k
for k,v in manifest['source_sha256'].items():assert sha(Path(k))==v,k
pin=dict(iso=sha(d/'EngacerOS-M14LOCAL.iso'),build=manifest['build_id'],commit=git)
assert pin['iso']==manifest['artifacts']['EngacerOS-M14LOCAL.iso']['sha256']
print(pin,len(manifest['artifacts']),len(manifest['source_sha256']))
(w/'pin.json').write_text(json.dumps(pin,indent=2)+'\n')
for script in ('base.py','trial.py','firefox.py','compare.py'):
    subprocess.run([sys.executable,'-u','-B',w/script]+([sys.argv[1],json.loads((w/'vendor-check.json').read_bytes())['sha256'],'firefox'] if script=='firefox.py' else []),check=True)







