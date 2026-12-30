from pathlib import Path
w=Path(__file__).parent.resolve()
import tempfile,ctypes as c,contextlib,json
u=c.CDLL('ucrtbase')
P,I,S,W,T,H=c.c_void_p,c.c_int,c.c_char_p,c.c_wchar_p,c.c_longlong,c.c_size_t
def fn(n,ret,*args):
 f=getattr(u,n)
 f.argtypes=args;f.restype=ret
 return f
assert fn('setlocale',S,I,S)(0,b'C')==b'C'
assert fn('_putenv',I,S)(b'TZ=UTC0')==0
fn('_tzset',None)()
e=fn('_errno',c.POINTER(I))()
A=I*9
st=fn('_wstat64i32',I,W,P)
inc=fn('_mbsinc',P,P)
dec=fn('_mbsdec',P,P,P)
message=fn('strerror',S,I)
local=fn('_localtime64_s',I,P,P)
mk=fn('_mktime64',T,P)
fmt=fn('strftime',H,P,H,S,P)
pat=b'%Y-%m-%d %H:%M:%S %j %w %a'
r=[0]*240
s=['']*16
v=c.create_string_buffer(48)
with tempfile.TemporaryDirectory(dir=w) as t:
 with contextlib.chdir(t):
    e[0]=0;r[0]=st('restart.bin',v);r[1]=e[0]
    Path('restart.bin').write_bytes((w/'challenge.bin').read_bytes())
    r[2]=st('restart.bin',v);r[3]=int.from_bytes(v.raw[6:8],'little')&0xf000
    r[4]=int.from_bytes(v.raw[20:24],'little');r[5]=int.from_bytes(v.raw[8:10],'little')
    r[6]=st('.',v);r[7]=int.from_bytes(v.raw[6:8],'little')&0xf000
r[8:10]=[902,1003]
buf=c.create_string_buffer(bytes([65,195,169,130,66,0]));p=c.addressof(buf)
for i in range(1,6):
 r[10+i]=inc(p+i-1)-p;r[16+i]=(dec(p,p+i) or p-1)-p
r[22]=int(not dec(p,p))
for i,n in enumerate([0,2,9,13,22,34,1432]):s[i]=message(n).decode()
for i,n in enumerate([0,951782400,1709251199,2147483648,4107542400,13569465599,-1]):
 t=A();k=32+i*14
 e[0]=0;r[k]=local(t,c.byref(T(n)));r[k+1]=e[0]
 if r[k]==0:
    r[k+2:k+11]=list(t)
    out=c.create_string_buffer(128);r[k+11]=fmt(out,128,pat,t)
    s[7+i]=out.value.decode();r[k+12]=mk(t)
for i,items in enumerate([[61,59,23,28,1,124,0,0,-1],[0,0,0,29,1,123,0,0,0],[-1,0,0,1,0,125,0,0,-1],[5,10,26,0,13,121,0,0,0],[0,0,0,1,0,70,0,0,-1]]):
 a=A(*items);k=144+i*12;e[0]=0;r[k]=mk(a);r[k+1]=e[0]
 r[k+2:k+11]=list(a)
 if not i:first=a
out=c.create_string_buffer(3);out[0]=b'X'
r[210]=fmt(out,3,pat,first);r[211]=int(not out.value)
p=w/'expected.json'
if p.exists():assert json.loads(p.read_bytes())==[r,s]
else:p.write_text(json.dumps([r,s],indent=2))
print(r[:23],s)
