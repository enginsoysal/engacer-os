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


    import struct
    opt=pe+24
    assert struct.unpack_from('<I',b,opt+28)[0]==0x580000
    assert not any(b[opt+136:opt+144])
    sections=opt+int.from_bytes(b[pe+20:pe+22],'little')
    p=[sections+i*40 for i in range(int.from_bytes(b[pe+6:pe+8],'little')) if b[sections+i*40:sections+i*40+5]==b'.priv']
    assert len(p)==1
    print('No relocation directory, private data VA',hex(0x580000+int.from_bytes(b[p[0]+12:p[0]+16],'little')))
