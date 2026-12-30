from pathlib import Path
w=Path(__file__).parent
import ctypes as c,json,struct
case=json.loads((w/'cases.json').read_bytes())
D,F=c.c_double,c.c_float
u=c.CDLL('ucrtbase');u.setlocale.restype=c.c_char_p
assert u.setlocale(0,b'C')==b'C'
u._errno.restype=c.POINTER(c.c_int)
ep=u._errno()
def fp(v):return struct.unpack('<d',struct.pack('<Q',v))[0]
def bits(x,t):return struct.unpack('<I' if t==F else '<Q',struct.pack('<f' if t==F else '<d',x))[0]
table=[]
for a,b,d,p in case['samples']:
 for name in case['names']:
    f=getattr(u,name)
    t=F if name.endswith('f') and name!='modf' else D
    params=[t(fp(a))]
    if name in ('_hypot','_hypotf','atan2f','fmodf','hypot','nextafterf','nexttoward','remainder','fma','fmaf'):params.append(t(fp(b)))
    if name in ('fma','fmaf'):params.append(t(fp(d)))
    if name in ('scalbn','scalbnf'):params.append(c.c_int(p))
    if name in ('modf','modff'):extra=t();params.append(c.pointer(extra))
    f.argtypes=list(map(type,params))
    f.restype=c.c_longlong if name=='llround' else c.c_long if name in ('lrintf','lround','lroundf') else t
    ep[0]=0
    v=f(*params)
    er=ep[0]
    table.append([(v&0xffffffff) if f.restype==c.c_long else (v&0xffffffffffffffff) if f.restype==c.c_longlong else bits(v,t),er])
    if name in ('modf','modff'):table[-1].append(bits(extra.value,t))
out=w/'expected.json'
assert len(table)==3200
if out.exists():assert table==json.loads(out.read_bytes())
else:out.write_text(json.dumps(table))
print(len(table),'Windows C locale results + errno')

