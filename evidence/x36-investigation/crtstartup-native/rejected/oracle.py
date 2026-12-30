from pathlib import Path
import ctypes as c,json
w=Path(__file__).parent
api=c.CDLL('ucrtbase')
api.setlocale.restype=c.c_char_p
if api.setlocale(0,b'C') != b'C':raise ValueError('C locale not selected')
ep=api._errno
ep.restype=c.POINTER(c.c_int)
fn=c.CFUNCTYPE(None,c.c_void_p,c.c_void_p,c.c_void_p,c.c_uint,c.c_size_t)(lambda *x:None)
h=api._set_thread_local_invalid_parameter_handler
h.argtypes=[c.c_void_p];h.restype=c.c_void_p
old=h(fn)
try:
 expected=[getattr(api,name)(n)&0xffffffff for n in range(-1,256) for name in ['tolower','isupper','islower','isspace']]
 src='AΩ🙂z'
 narrow=b'Ab_cd 403'
 for k in (0,1,3,4,5,12):
    expected.extend([api.__strncnt(narrow,k),api.wcsnlen(src,k)])
 for reject in (b'_',b'z',b'3',b'Ab',b''):
    expected.append(api.strcspn(narrow,reject))
 rows=[]
 for cap,text in [(6,src),(5,src),(1,''),(6,None),(0,src)]:
    dst=(c.c_uint16*8)(*([0x4141]*8))
    p=ep()
    p[0]=0
    rc=api.wcscpy_s(c.byref(dst,2),cap,text)
    rows.append([rc,p[0],*dst])
 print(rows)
 data=json.dumps(dict(values=expected,wide=rows),indent=2)
 p=w/'expected.json'
 if p.exists():assert p.read_text()==data
 else:p.write_text(data)
finally:h(old)

