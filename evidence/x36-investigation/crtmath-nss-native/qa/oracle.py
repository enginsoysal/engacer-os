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
for a,b in zip(case['a'],case['b']):
 for name in case['names']:
    f=getattr(u,name)
    t=F if name=='sqrtf' else D
    extra=name in ('atan2','fmod')
    f.argtypes=[t]*(1+extra);f.restype=t
    args=[fp(a)]+([fp(b)] if extra else [])
    ep[0]=0
    v=f(*args)
    er=ep[0]
    table.append([bits(v,t),er])
out=w/'expected.json'
assert len(table)==1280
if out.exists():assert table==json.loads(out.read_bytes())
else:out.write_text(json.dumps(table))
print(len(table),'Windows UCRT reference values and errno')
