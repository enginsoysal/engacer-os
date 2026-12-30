from pathlib import Path
import ctypes as c,json,struct
w=Path(__file__).parent
a=c.CDLL('ucrtbase');D=c.c_double;I=c.c_int
a.setlocale.restype=c.c_char_p
assert a.setlocale(0,b'C')==b'C'
a._errno.restype=c.POINTER(I);ep=a._errno()
class Event(c.Structure):
 _fields_=[('kind',I),('name',c.c_char_p),('x',D),('y',D),('result',D)]
bits=lambda x:struct.unpack('<Q',struct.pack('<d',x))[0]
for f in [a.ceil,a.floor,a.ldexp,a.log10]:
 f.restype=D;f.argtypes=[D,I] if f is a.ldexp else [D]
rows=[]
def record(f,*args):
 ep[0]=0
 v=f(*args);err=ep[0];rows.extend([bits(v),err])
for x,n in json.loads((w/'cases.json').read_bytes()):
 d=D.from_buffer_copy(struct.pack('<Q',x))
 record(a.ceil,d);record(a.floor,d);record(a.ldexp,d,n);record(a.log10,d)
@c.CFUNCTYPE(I,c.POINTER(Event))
def handler(p):
 e=p.contents
 events.extend([e.kind,1 if e.name==b'ldexp' else 2 if e.name==b'log10' else 3,bits(e.x),bits(e.y),bits(e.result)])
 e.result=123.25+e.kind
 return 1
a.__setusermatherr.argtypes=[c.c_void_p];a.__setusermatherr.restype=None
a.__setusermatherr(handler)
try:
 for f,args in [(a.ldexp,(3.,1300)),(a.ldexp,(1.,-1200)),(a.log10,(-2.,)),(a.log10,(-0.,)),(a.log10,(10.,))]:
    events=[]
    record(f,*args)
    assert len(events) in (0,5)
    print(f.__name__,args,events,rows[-2:])
    rows.extend([len(events)//5]+(events or [0]*5))
finally:a.__setusermatherr(None)
record(a.log10,-2.)
p=w/'expected.json'
if p.exists():assert rows==json.loads(p.read_bytes())
else:p.write_text(json.dumps(rows,indent=2))
