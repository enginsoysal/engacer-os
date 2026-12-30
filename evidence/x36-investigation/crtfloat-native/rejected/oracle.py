from pathlib import Path
import ctypes as c,json,struct
w=Path(__file__).parent
a=c.CDLL('ucrtbase')
def api(n,t,*params):
 f=getattr(a,n);f.restype=t;return f(*params)
v=json.loads((w/'cases.json').read_bytes())
D=c.c_double;F=c.c_float
d=lambda x:D.from_buffer_copy(struct.pack('<Q',x))
f=lambda x:F.from_buffer_copy(struct.pack('<I',x))
bits=lambda x:struct.unpack('<Q',struct.pack('<d',x))[0]
fbits=lambda x:struct.unpack('<I',struct.pack('<f',x))[0]
ep=api('_errno',c.POINTER(c.c_int))
rows=[]
for i,(x,y) in enumerate(zip(v['d'],v['f'])):
 e=c.c_int(737)
 r=[api('_dsign',c.c_int,d(x)),api('_fdsign',c.c_int,f(y)),api('_dclass',c.c_short,d(x)),api('_fdclass',c.c_short,f(y)),bits(api('frexp',D,d(x),c.byref(e))),e.value,bits(api('copysign',D,d(x),d(x^(1<<63))))]
 rows.append(r)
for x,y in v['p']:
 ep[0]=0
 z=api('pow',D,d(x),d(y));err=ep[0]
 ep[0]=0
 zf=api('powf',F,F(d(x).value),F(d(y).value));ef=ep[0]
 rows.append([bits(z),err,fbits(zf),ef])
p=w/'expected.json'
if p.exists():assert rows==json.loads(p.read_bytes())
else:p.write_text(json.dumps(rows,indent=2))
print(rows[7:10])
print([(i,hex(r[0]),r[1],hex(r[2]),r[3]) for i,r in enumerate(rows[20:]) if r[1] or r[3]])
