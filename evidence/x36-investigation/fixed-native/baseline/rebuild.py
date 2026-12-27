from pathlib import Path
import tempfile,json
from fixtures import build,w,sha
if not __debug__:raise RuntimeError('No -O')
data=json.loads((w/'fixtures.json').read_bytes())['pages']
with tempfile.TemporaryDirectory() as d:
    tmp=Path(d)
    exe=tmp/'pages.exe'
    build(tmp,exe,0)
    b=exe.read_bytes()
    assert sha(b)==data['files']['pages.exe']
    pe=int.from_bytes(b[60:64],'little')
    assert b[pe:pe+6]==b'PE\0\0\x4c\x01' and b[pe+24:pe+26]==b'\x0b\x01'
    assert b'VirtualProtect\0' in b
    print('PE32',len(b),sha(b))

