from pathlib import Path
import sys,subprocess
w=Path(__file__).resolve().parent
sys.path.insert(0,str(Path('tests/m14').resolve()))
import h10_guest as h
if subprocess.check_output(['git','status','--porcelain']):raise RuntimeError('dirty checkout')
manifest=h.load(Path('dist/m14local-build-manifest.json'))
if manifest['milestone']!='M14':raise RuntimeError('incomplete media')
pin=dict(build=manifest['build_id'],iso=h.digest(Path('dist/EngacerOS-M14LOCAL.iso')))
print(pin,flush=True)
h.PIN.update(pin)
h.media()
out=w/'final'
out.mkdir()
h.save(out/'pin.json',pin)
h.h08_base.main(out/'base',next((w.parent/'h04').glob('*.msi')),pin['build'],pin['iso'])
print('Base ready',flush=True)
