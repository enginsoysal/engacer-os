from pathlib import Path
import ctypes as c,json,math,struct
w=Path(__file__).parent
a=c.CDLL('ucrtbase')
a.setlocale.restype=c.c_char_p
assert a.setlocale(0,b'C')==b'C' and c.sizeof(c.c_longdouble)==8
a._errno.restype=c.POINTER(c.c_int)
ep=a._errno()
results=[]
for i,x in enumerate(json.loads((w/'cases.json').read_bytes())):
 d=struct.unpack('<d',struct.pack('<Q',x))[0]
 for name,t in [('lgamma',c.c_double),('lgammaf',c.c_float),('lgammal',c.c_longdouble)]:
    v=t(d)
    f=getattr(a,name);f.restype=t;f.argtypes=[t]
    ep[0]=0
    rc=f(v);err=ep[0]
    pole=math.isfinite(v.value) and v.value<=0 and v.value.is_integer()
    ref=math.inf if pole else math.lgamma(v.value)
    results.append(dict(name=name,input=v.value.hex(),win=rc.hex(),errno=err,math=ref.hex(),pole=pole))
p=w/'expected.json'
if p.exists():assert results==json.loads(p.read_bytes())
else:p.write_text(json.dumps(results,indent=2))
print('poles',len([t for t in results if t['pole']]),'unexpected errno',[(i,t['errno']) for i,t in enumerate(results) if t['errno']!=34*int(t['pole'])])
