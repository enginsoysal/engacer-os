"""Reproduce the installed disk for a clean checkout of either build."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path('tests/m14').resolve()))
import h10_guest as h
assert __debug__
out=Path(sys.argv[1]).resolve()
package=Path(sys.argv[2]).resolve()
manifest=h.load(Path('dist/m14local-build-manifest.json'))
pin=dict(build=manifest['build_id'],iso=h.digest(Path('dist/EngacerOS-M14LOCAL.iso')))
assert manifest['artifacts']['EngacerOS-M14LOCAL.iso']['sha256']==pin['iso']
print(pin,flush=True)
h.h08_base.main(out,package,pin['build'],pin['iso'])
