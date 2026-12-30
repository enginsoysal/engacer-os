import tempfile,hashlib,struct,json
from pathlib import Path
from fixtures import build,source,w
with tempfile.TemporaryDirectory() as d:
    p=Path(d)/'payload.exe'
    build(Path(d),p,0)
    b=p.read_bytes()
    base=struct.unpack_from('<I',b,60)[0]
    assert b[:2]==b'MZ' and b[base:base+4]==b'PE\0\0'
    machine,n=struct.unpack_from('<HH',b,base+4)
    optional=struct.unpack_from('<H',b,base+20)[0]
    entry=struct.unpack_from('<I',b,base+40)[0]
    table=base+24+optional
    executable=False
    for i in range(n):
        pos=table+i*40
        addr,size,offset=struct.unpack_from('<III',b,pos+12)
        flags=struct.unpack_from('<I',b,pos+36)[0]
        if flags&0x20000000 and addr<=entry<addr+size and offset+size<=len(b): executable=True
    pe=dict(machine=machine,entry=entry,executable=executable,size=len(b),sha256=hashlib.sha256(b).hexdigest())
    print(json.dumps(pe))
