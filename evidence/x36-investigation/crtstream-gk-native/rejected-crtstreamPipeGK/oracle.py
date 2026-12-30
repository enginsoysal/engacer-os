from pathlib import Path
w=Path(__file__).parent
import ctypes as C,json,struct,tempfile
seed=(w/'challenge.bin').read_bytes()
raw=('%d ABC99\r\n-13.25|tail\r\nZ'%(1000+seed[7])).encode()
P=C.c_void_p;H=C.c_uint64;I=C.c_int;S=C.c_char_p
u=C.CDLL('ucrtbase');u.setlocale.restype=S
assert u.setlocale(0,b'C')==b'C'
fn=u.__stdio_common_vfscanf;fn.argtypes=[H,P,S,P,P];fn.restype=I
u._errno.restype=C.POINTER(I);ep=u._errno()
u._wfopen.restype=P;u._wfopen.argtypes=[C.c_wchar_p]*2
for f in [u.feof,u.ftell,u.fgetc,u.fclose]:f.argtypes=[P]
u.fseek.argtypes=[P,I,I]
flags=[(0,0),(1,1),(0,2),(4,4),(2,3),(0,7),(2,0xffffffff)]
u._set_abort_behavior.argtypes=[C.c_uint]*2
old=u._set_abort_behavior(0,0)
try:flagresults=[u._set_abort_behavior(*pair) for pair in flags]
finally:u._set_abort_behavior(old,0xffffffff)
rows=[];cases=[]
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'own.dat';p.write_bytes(raw)
 for opt in (0,1):
  for mode in ('rb','rt'):
   f=u._wfopen(str(p),mode);assert f
   cases.append(' start("%s");'%mode)
   for fmt,kind in [('%d%n','ii'),(' %3[A-Z]%u','si'),(' %lf','i'),('%d','i'),('@get',''),('%s','s'),(' %c','s'),('%d','i'),('@seek',''),('%*d %3c%n','si'),('@get','')]:
    b=(C.c_ubyte*64)(*([165]*64));params=[];text=[]
    for i,k in enumerate(kind):
        params.append(C.addressof(b)+8+i*24);text.append('P(%d)'%i)
        if opt and k=='s':params.append(16);text.append('16')
    arg=(H*len(params))(*params);ep[0]=0
    if fmt=='@get':result=u.fgetc(f)
    elif fmt=='@seek':result=u.fseek(f,0,0)
    else:result=fn(opt,f,fmt.encode(),None,arg)
    rows.append([result,ep[0],u.ftell(f),int(bool(u.feof(f))),bytes(b).hex()])
    cases.append(' test(%d,%s%s);'%(opt,json.dumps(fmt),''.join(','+t for t in text)))
   cases.append(' finish();')
   assert not u.fclose(f)
cases=['static const char data[]='+json.dumps(raw.decode())+';','static U flags[][2]='+str(flags).replace('(','{').replace(')','}').replace('[','{').replace(']','}')+';','static void run(void){']+cases+['}']
p=w/'expected.json';q=w/'cases.h';outputs=[raw.hex(),flagresults,rows]
if p.exists():assert outputs==json.loads(p.read_bytes()) and q.read_text().splitlines()==cases
else:p.write_text(json.dumps(outputs,indent=2));q.write_text('\n'.join(cases)+'\n')
print(flagresults,len(rows))

