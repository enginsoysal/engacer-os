from pathlib import Path
w=Path(__file__).parent
import ctypes as c,json,struct
case=json.loads((w/'cases.json').read_bytes())
D,F=c.c_double,c.c_float
u=c.CDLL('ucrtbase')
u._errno.restype=c.POINTER(c.c_int)
ep=u._errno()
def fp(v):return struct.unpack('<d',struct.pack('<Q',v))[0]
def bits(x,t):return struct.unpack('<I' if t==F else '<Q',struct.pack('<f' if t==F else '<d',x))[0]
table=[]
for a in case['a']:
 for name in case['names']:
    f=getattr(u,name)
    t=F if name.endswith('f') else D
    f.argtypes=[t];f.restype=c.c_long if name=='lrint' else t
    ep[0]=0
    v=f(fp(a))
    er=ep[0]
    table.append([(v&0xffffffff) if name=='lrint' else bits(v,t),er])
out=w/'expected.json'
assert len(table)==864
u.srand.argtypes=[c.c_uint];u.srand.restype=None
rng=[]
for s in case['seeds']:
 u.srand(s);row=[u.rand() for i in range(24)]
 u.srand(s);check=[u.rand() for i in range(8)]
 assert row[:8]==check
 rng.extend(row+check)
assert len(rng)==256
if out.exists():assert [table,rng]==json.loads(out.read_bytes())
else:out.write_text(json.dumps([table,rng]))
print(len(table),'Windows UCRT reference values and errno,',len(rng),'rand outputs')
