"""Replay only after the one-time MSI has produced a fully verified private guest disk."""
import hashlib,sys,shutil,json
from pathlib import Path
w=Path(__file__).parent.resolve()
orig=w/'vri64/result'
data=json.loads((orig/'observation.json').read_bytes())
disk=Path((orig/'disk').read_text())
assert disk.is_file() and disk.name=='owned.img' and disk.is_relative_to(w/'scratch')
fixture=json.loads((w/'vri64/fixtures.json').read_bytes())['vriqa']
dest='/Applications/Windows/'+fixture['product']+'/'
assert len(fixture['files'])==35
for name,sha in fixture['files'].items():assert data['boot1-end']['hashes'][dest+name]['sha256']==sha
assert dest+'product.bin' in data['boot1-end']['files']
out=Path(sys.argv[1]).resolve();out.mkdir(exist_ok=False)
(out/'vri64').mkdir()
shutil.copyfile(w/'vri64/fixtures.json',out/'vri64/fixtures.json')
with disk.open('rb') as f:raw=hashlib.file_digest(f,'sha256').hexdigest()
(out/'disk').write_text(str(disk))
(out/'base.json').write_text(json.dumps(dict(build=data['build'],files=data['boot1-end']['files'],disk=raw)))
for k in ['reference.json','base.py','pin.json']:shutil.copyfile(w/k,out/k)
s=(w/'control.py').read_text().replace('    clean(tree)','    assert roots["vriqa"]+"/product.bin" in tree')
s=s[:s.index('    for key in (')]+s[s.index('    for vpath,relative'):]
s=s.replace("if newapp('vriqa'):","if roots['vriqa']+'/product.bin' in data[tag+'-begin']['files']:")
s=s.replace("                        launch('vriqa'","                        for f,d in cases['vriqa']['files'].items():assert data[tag+'-begin']['hashes'][roots['vriqa']+'/'+f]['sha256']==d\n                        launch('vriqa'")
(out/'control.py').write_text(s.replace('filters=[ip]','filters=[ip,ip-0x140000000+0x110000000]'))
print('Install verified native.json and assets for target build in',out)
print('From source directory run python -B',out/'control.py',out/'vri64/inputs',out,'vri64')

