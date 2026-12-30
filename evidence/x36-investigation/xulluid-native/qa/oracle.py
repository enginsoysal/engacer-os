from pathlib import Path
import ctypes as c,json,struct
w=Path(__file__).parent
a=c.WinDLL('advapi32',use_last_error=True)
k=c.WinDLL('kernel32',use_last_error=True)
k.LocalFree.argtypes=[c.c_void_p]
k.LocalFree.restype=c.c_void_p
f=a.ConvertSidToStringSidA;f.argtypes=[c.c_void_p,c.POINTER(c.c_void_p)]
rows=[];cases=[]
for i,authority in enumerate((0,1,5,0xffffffff,0x100000000,0x123456789abc,0xffffffffffff,5,5)):
 n=(0,1,4,1,3,7,15,1,16)[i];rev=2 if i==7 else 1
 b=bytes([rev,n])+authority.to_bytes(6,'big')+b''.join(struct.pack('<I',(0xffffffff-j*3456709)&0xffffffff) for j in range(n))
 buf=c.create_string_buffer(b,80)
 p=c.c_void_p();c.set_last_error(0);ok=f(buf,c.byref(p))
 e=c.get_last_error() if not ok else 0
 s=c.string_at(p.value).decode('ascii') if ok else ''
 if ok:assert not k.LocalFree(p)
 print(i,ok,e,s[:48])
 rows.append([b.hex(),ok,e,s]);cases.append('{'+','.join(map(str,b))+'},')
(w/'cases.h').write_text('\n'.join(cases)+'\n')
(w/'expected.json').write_text(json.dumps(rows))
