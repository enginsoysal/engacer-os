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
rows=[]
cases,out=json.loads((w/'cases.json').read_bytes())
try:
 for text,base in cases:
    b=c.create_string_buffer(text.encode())
    ep[0]=0;v=a.atoi(b);rows.extend([v,ep[0]])
    for n,t in [('strtol',c.c_long),('_strtoui64',c.c_uint64)]:
        f=getattr(a,n);f.argtypes=[P,c.POINTER(P),I];f.restype=t
        end=P(123)
        ep[0]=0;v=f(b,c.byref(end),base);err=ep[0]
        offset=end.value-c.addressof(b) if end.value and end.value!=123 else -1 if not end.value else -2
        rows.extend([v,offset,err])
 for value,base,cap in out:
    b=(c.c_ubyte*37)(*([175]*37))
    ep[0]=0;v=a._ltoa_s(value,c.byref(b,1),S(cap),base);rows.extend([v,ep[0],*b])
finally:h(old)
print(len(rows),rows[27*8:30*8])
p=w/'expected.json'
if p.exists():assert rows==json.loads(p.read_bytes())
else:p.write_text(json.dumps(rows,indent=2))
