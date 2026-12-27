from pathlib import Path
import tempfile,hashlib,json
from fixtures import build,w
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/'delayprobe.exe'
    build(Path(tmp),path,0)
    sha=hashlib.sha256(path.read_bytes()).hexdigest()
    pin=json.loads((w/'fixtures.json').read_bytes())['delayprobe']['files']['delayprobe.exe']
    if sha!=pin:raise ValueError((sha,pin))
    print(w.name,sha,'identical')

    import struct
    b=path.read_bytes()
    def u(pos):return struct.unpack_from('<I',b,pos)[0]
    def us(pos):return struct.unpack_from('<H',b,pos)[0]
    pe=u(0x3c)
    opt=pe+24
    base=u(opt+28)
    if base!=0x400000 or u(opt+136) or u(opt+140):raise ValueError('base or relocations')
    sections=opt+us(pe+20)
    def off(rva):
        for i in range(us(pe+6)):
            s=sections+i*40
            delta=rva-u(s+12)
            if 0<=delta<u(s+16):return u(s+20)+delta
        raise ValueError('unbacked RVA')
    def string(rva):
        start=off(rva)
        return b[start:b.index(0,start)].decode('ascii')
    rva=u(opt+96+13*8)
    d=off(rva)
    attrs,name,handle,table,names,bound,unload,ts=struct.unpack_from('<8I',b,d)
    if attrs!=1 or bound or unload or ts or any(b[d+32:d+64]):raise ValueError('unexpected descriptor')
    records={}
    for i in range(3):
        nr=u(off(names+4*i))
        thunk=u(off(table+4*i))
        if not nr and not thunk:break
        records[string(nr+2)]=dict(slot=base+table+4*i,thunk=thunk,name=base+nr+2)
    if string(name)!='MSVCRT.dll' or not records:raise ValueError('unexpected module')
    result=dict(exe=sha,descriptor=base+rva,handle=base+handle,records=records)
    print(json.dumps(result,sort_keys=True))
    layout=w/'layout.json'
    if layout.exists() and json.loads(layout.read_bytes())!=result:raise ValueError('layout differs')
    if not layout.exists():layout.write_text(json.dumps(result,indent=2))


