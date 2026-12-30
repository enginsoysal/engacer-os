import ctypes as C,json,sys,tempfile
from pathlib import Path
w=Path(__file__).parent
b=(w/'challenge.bin').read_bytes()
v=int.from_bytes(b[:8],'little')
s=''.join(chr(65+n%26) for n in b[8:24])
samples=[(0,0,96,0,'%s/%ls/%hs',[s,'Ωmega','A']),
 (0,4,96,0,'%s/%ls/%hs',['Ωmega','δelta','café'.replace('é','e')]),
 (0,2,96,0,'%d|%#08x|%llu|%+05d',[-2147483648,0xace,v,-13]),
 (0,4,96,0,'%s|%ls|%c|%c',[0,0,0,90]),
 (0,4,96,0,'%-20.5s:%05d:%#o %%',[s,128,64]),
 (0,0,96,0,'%.2ls-%s-%d',['āĀ','test',185]),
 (1,4,96,95,'%s | %ls | %d',['ắ',s,-5])]
for flag in (0,1,2,4):
 for size in (0,1,3,4,5):samples.append((0,flag,size,0,'abcd',[]))
 for size,limit in [(4,-1),(3,2),(4,4),(5,4),(5,0)]:samples.append((1,flag,size,limit,'abcd',[]))
samples+=[(2,0,0,0,'%s|%I64u|%#x\n',[s,v,0xace]),(2,1,0,0,'%c%c%c',[65,0,90]),(2,2,0,0,'%0300d',[-111]),(2,4,0,0,'[%s][%d]',[s,-1])]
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
 p=Path(d)/'own'
 f=a._wfopen(str(p),'wb');assert f
 try:
  for i,(k,opt,cap,lim,fmt,params) in enumerate(samples):
   fixed=[];decl=[]
   for j,x in enumerate(params):
    if isinstance(x,str):
     wide=(i==0 and j==1) or (i==1 and j<2) or (i==4 and j==0) or (i==5 and j==0) or i==6
     fixed.append(C.create_unicode_buffer(x) if wide else C.create_string_buffer(x.encode()))
     decl.append(('L' if wide else '')+json.dumps(x))
    else:fixed.append(x);decl.append(hex(x%2**64)+'ULL')
   va=(H*(len(fixed)+1))(*[x if type(x)==int else C.addressof(x) for x in fixed])
   out=(C.c_ubyte*208)(*([165]*208))
   dst=C.byref(out,8)
   fn=[a.__stdio_common_vswprintf,a.__stdio_common_vsnwprintf_s,a.__stdio_common_vfprintf][k]
   args=[[H(opt),dst,H(cap),C.c_wchar_p(fmt)],[H(opt),dst,H(cap),H(lim),C.c_wchar_p(fmt)],[H(opt),P(f),C.c_char_p(fmt.encode())]][k]
   ep=a._errno();ep[0]=0
   rc=fn(*args,None,va)
   rows.append([rc,ep[0],bytes(out).hex()])
   lines.append(f'call({i},{k},{opt},{cap},{lim},'+('L' if k!=2 else '')+json.dumps(fmt)+''.join(','+t for t in decl)+');')
 finally:
  seth(old);assert a.fclose(f)==0
 data=p.read_bytes()
for n,z in [('expected.json',json.dumps([rows,data.hex()],indent=2)),('cases.inc','\n'.join(lines)+'\n')]:
 path=w/n
 if path.exists():assert path.read_text()==z
 else:path.write_text(z)
print(len(rows),len(data),rows[-1][0])
