from pathlib import Path
w=Path(__file__).parent
import ctypes as c,json,calendar
u=c.CDLL('ucrtbase');P,I,S,W,T,H=c.c_void_p,c.c_int,c.c_char_p,c.c_wchar_p,c.c_longlong,c.c_size_t
def fn(n,ret,*args):
 f=getattr(u,n)
 f.argtypes=args;f.restype=ret
 return f
assert fn('setlocale',S,I,S)(0,b'C')==b'C'
tz=fn('__timezone',c.POINTER(I))
name=fn('__tzname',c.POINTER(S))
settz=fn('_tzset',None)
put=fn('_putenv_s',I,S,S)
utc=fn('_gmtime64',c.POINTER(I),P)
loc=fn('_localtime64',c.POINTER(I),P)
safe=fn('_gmtime64_s',I,P,P)
mk=fn('_mktime64',T,P)
fmt=fn('wcsftime',H,P,H,W,P)
A=I*9
stamps=[calendar.timegm((2024,m,d,h,mi,s)) for m,d,h,mi,s in ((1,1,1,2,3),(7,1,1,2,3),(2,29,23,59,59),(3,10,6,59,59),(3,10,7,0,0),(3,10,7,0,1),(11,3,5,59,59),(11,3,6,0,0),(11,3,6,0,1),(12,31,23,59,59))]
zones=['UTC0','JST-9','PST8','EST5EDT']
form='%Y-%m-%d %H:%M:%S %a %j'
results=[]
def add(*a):results.extend(a)
for zone in zones:
 assert put(b'TZ',zone.encode())==0
 settz()
 print(zone,tz()[0],name()[0],name()[1])
 add(0,tz()[0])
 for k in range(2):add(*((name()[k] or b'')+bytes(8))[:8])
 for stamp in stamps:
    timestamp=T(stamp);d=A();add(safe(d,c.byref(timestamp)),*d)
    t=utc(c.byref(timestamp));add(*t[:9])
    l=loc(c.byref(timestamp));add(int(c.addressof(t.contents)==c.addressof(l.contents)),*l[:9])
    b=(c.c_ushort*48)(*([165]*48));add(fmt(b,48,form,l),*b)
    add(mk(l),*l[:9])
 m=A(0,0,12,30,1,124,0,0,-1);add(mk(m),*m)
p=w/'expected.json';q=w/'cases.h'
header='static const char*zones[]={' + ','.join(map(json.dumps,zones))+'};\nstatic L stamps[]={'+','.join(map(str,stamps))+'};\nstatic W format[]=L'+json.dumps(form)+';\n'
if p.exists():assert results==json.loads(p.read_bytes()) and q.read_text()==header
else:p.write_text(json.dumps(results));q.write_text(header)
print(len(results),results[:30])

