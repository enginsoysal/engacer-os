import ctypes as C,json,sys,tempfile
from pathlib import Path
w=Path(__file__).parent
b=(w/'challenge.bin').read_bytes()
v=int.from_bytes(b[:8],'little')
s=''.join(chr(65+n%26) for n in b[8:24])
samples=[]
for k in (1,2):
 for flag in (0,4):
    samples.extend([(k,flag,0,0,'X%lsY',['Ω']),(k,flag,0,0,'XΩY',[])])
a=C.CDLL('ucrtbase');P=C.c_void_p;H=C.c_uint64;I=C.c_int
a.setlocale.restype=C.c_char_p
assert a.setlocale(0,b'C')==b'C'
a._errno.restype=C.POINTER(I)
h=C.CFUNCTYPE(None,P,P,P,C.c_uint,H)(lambda *x:None)
seth=a._set_thread_local_invalid_parameter_handler;seth.argtypes=[P];seth.restype=P;old=seth(h)
a._wfopen.restype=P;a._wfopen.argtypes=[C.c_wchar_p,C.c_wchar_p]
a.fclose.argtypes=[P]
rows=[];lines=[]
with tempfile.TemporaryDirectory() as d:
 paths=[Path(d)/'binary',Path(d)/'text']
 files=[a._wfopen(str(p),m) for p,m in zip(paths,['wb','wt'])];assert all(files)
 try:
  for i,(k,opt,cap,lim,fmt,params) in enumerate(samples):
   fixed=[];decl=[]
   for j,x in enumerate(params):
    if isinstance(x,str):
     wide=k and (opt==4 or fmt=='X%lsY')
     fixed.append(C.create_unicode_buffer(x) if wide else C.create_string_buffer(x.encode()))
     decl.append(('L' if wide else '')+json.dumps(x))
    else:fixed.append(x);decl.append(hex(x%2**64)+'ULL')
   va=(H*(len(fixed)+1))(*[x if type(x)==int else C.addressof(x) for x in fixed])
   out=(C.c_ubyte*112)(*([165]*112))
   dst=C.byref(out,8)
   fn=a.__stdio_common_vfwprintf_s if k else a.__stdio_common_vsnprintf_s
   args=[H(opt),P(files[k-1]),C.c_wchar_p(fmt)] if k else [H(opt),dst,H(cap),H(lim),C.c_char_p(fmt.encode())]
   ep=a._errno();ep[0]=0
   rc=fn(*args,None,va)
   rows.append([rc,ep[0],bytes(out).hex()])
   lines.append(f'call({i},{k},{opt},{cap},{lim},'+('L' if k else '')+json.dumps(fmt)+''.join(','+t for t in decl)+');')
 finally:
  seth(old)
  for f in files:assert a.fclose(f)==0
 data=[p.read_bytes().hex() for p in paths]
for n,z in [('expected.json',json.dumps([rows,data],indent=2)),('cases.inc','\n'.join(lines)+'\n')]:
 path=w/n
 if path.exists():assert path.read_text()==z
 else:path.write_text(z)
print(len(rows),[len(v)//2 for v in data],[(r,e) for r,e,_ in rows[-10:]])
