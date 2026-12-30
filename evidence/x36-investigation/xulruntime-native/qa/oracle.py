from pathlib import Path
import ctypes as C,json
w=Path(__file__).parent
lib=C.CDLL('ucrtbase')
assert lib.setlocale(0,b'C')
lib._control87.restype=C.c_uint
x=lib._control87(0,0)
rows=[]
try:
 for rnd in [0x100,0x200,0x300,0]:
    rows.extend([lib._control87(rnd,0x300)&0x300, lib.fegetround(), lib._control87(0,0)&0x300])
finally:lib._control87(x,0x300)
outs=[]
for err,n in [(0,80),(2,80),(9,80),(13,80),(22,80),(34,80),(2,5),(13,1)]:
 buf=C.create_string_buffer(80)
 result=lib.strerror_s(buf,n,err)
 outs.append([result,buf.value.decode('ascii')])
print(rows,outs)
p=w/'expected.json'
if p.exists():assert [rows,outs]==json.loads(p.read_bytes())
else:p.write_text(json.dumps([rows,outs]))
