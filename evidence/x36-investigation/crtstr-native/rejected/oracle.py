from pathlib import Path
import ctypes as c,json
w=Path(__file__).parent
a=c.CDLL('ucrtbase');P=c.c_void_p;I=c.c_int;S=c.c_size_t
a.setlocale.restype=c.c_char_p
assert a.setlocale(0,b'C')==b'C'
a._errno.restype=c.POINTER(I);ep=a._errno()
h=a._set_thread_local_invalid_parameter_handler;h.argtypes=[P];h.restype=P
fn=c.CFUNCTYPE(None,P,P,P,c.c_uint,S)(lambda *x:None)
old=h(fn)
def api(n,t,*params):
 f=getattr(a,n);f.restype=t;return f(*params)
def sign(x):return int(x>0)-int(x<0)
seed=(w/'challenge.bin').read_bytes()
raw=bytes([65,98,233,128,seed[1]|1,0])
wide='Ab\u00e9\u03a9\U0001f600'
rows=[a.isxdigit(i) for i in range(-1,256)]
for x,y in [(b'Ab',b'aB'),(b'abc',b'ab'),(b'',b'abc'),(b'\xff',b'\x01'),(b'\xe9',b'\xc9'),(raw,raw),(b'Z',b'a')]:
 rows.extend([sign(a.strcmp(x,y)),sign(a._stricmp(x,y))])
for x,y in [('A','a'),('\uffff','\u1234'),('','b'),(wide,wide),(wide,'Ab\u00e9\u03a9')]:
 rows.append(sign(a.wcscmp(x,y)))
rows.extend([api('strlen',S,raw),api('wcslen',S,wide)])
b=c.create_unicode_buffer(wide)
for key in ['','bA','\u03a9','\U0001f600','z','\u00e9']:
 p=api('wcspbrk',P,b,key)
 rows.append((p-c.addressof(b))//2 if p else -1)
for n in range(9):
 rawbuf=(c.c_ubyte*10)(*([167]*10))
 widebuf=(c.c_uint16*10)(*([0x4141]*10))
 rows.append(api('strnlen',S,raw,S(n)))
 for name,buf,v,l in [('strncpy',rawbuf,raw,1),('wcsncpy',widebuf,wide,2)]:
    dest=c.byref(buf,l);p=api(name,P,dest,v,S(n));rows.extend([int(p==c.addressof(buf)+l),*buf])
buf=(c.c_uint16*10)(*([0x4141]*10))
rows.extend([int(api('wcscpy',P,c.byref(buf,2),wide)==c.addressof(buf)+2),*buf])
try:
 for n in [7,6,3,1,0]:
    buf=(c.c_uint16*10)(0x4141,97,233,969,0xd83d,0xde00,122,0,0x4141,0x4141)
    ep[0]=0
    rc=api('_wcsupr_s',I,c.byref(buf,2),S(n))
    rows.extend([rc,ep[0],*buf])
 for n in [8,7,6,5,4,3,2,1,0]:
    buf=(c.c_uint16*10)(0x4141,65,66,0,*([0x4141]*6))
    ep[0]=0
    rc=api('wcscat_s',I,c.byref(buf,2),S(n),'\u03a9\U0001f600z')
    rows.extend([rc,ep[0],*buf])
finally:h(old)
print(len(rows),rows[257:284])
p=w/'expected.json'
if p.exists():assert rows==json.loads(p.read_bytes())
else:p.write_text(json.dumps(rows,indent=2))
