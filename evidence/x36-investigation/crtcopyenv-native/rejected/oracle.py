import ctypes as C,json
from pathlib import Path
w=Path(__file__).parent
s='aΩΔ文z'
cases=[(1,8,s,8),(1,6,s,5),(1,5,s,4),(1,5,s,5),(1,4,s,7),(1,1,s,1),(1,1,s,-1),(1,3,s,-1),(1,6,s,-1),(1,8,'',4),(1,8,None,0),(1,8,None,2),(1,0,s,1),(0,0,None,0),(0,8,s,5),(1,4,'a\0b',3),(1,7,s,0),(1,2,'😀',-1),(1,3,'😀',-1),(1,0,None,0)]
a=C.CDLL('ucrtbase');P=C.c_void_p;H=C.c_uint64;I=C.c_int
a._errno.restype=C.POINTER(I)
h=C.CFUNCTYPE(None,P,P,P,C.c_uint,H)(lambda *x:None)
seth=a._set_thread_local_invalid_parameter_handler;seth.argtypes=[P];seth.restype=P;old=seth(h)
a.wcsncpy_s.argtypes=[P,H,C.c_wchar_p,H]
rows=[];lines=[]
try:
 for i,(dst,cap,src,n) in enumerate(cases):
    raw=(C.c_ushort*12)(*([0xA55A]*12));ep=a._errno();ep[0]=0
    rc=a.wcsncpy_s(C.byref(raw,4) if dst else None,cap,src,n)
    rows.append([rc,ep[0],*raw])
    t='0' if src is None else 'L'+json.dumps(src).replace(r'\u0000',r'\000').replace(r'\ud83d\ude00',r'\U0001f600')
    lines.append(f'call({i},{dst},{cap},{t},{n});')
finally:seth(old)
for n,z in [('expected.json',json.dumps(rows)),('cases.inc','\n'.join(lines)+'\n')]:
 path=w/n
 if path.exists():assert path.read_text()==z
 else:path.write_text(z)
print(len(rows))
