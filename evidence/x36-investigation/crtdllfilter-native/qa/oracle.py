from pathlib import Path
import ctypes as c,json
w=Path(__file__).parent
a=c.CDLL('ucrtbase')
a.signal.argtypes=[c.c_int,c.c_void_p];a.signal.restype=c.c_void_p
for f in (a._seh_filter_dll,a._seh_filter_exe):f.argtypes=[c.c_uint,c.c_void_p];f.restype=c.c_int
records=(c.c_uint*64)();context=(c.c_uint64*256)()
pointers=(c.c_void_p*2)(c.addressof(records),c.addressof(context))
seed=(w/'challenge.bin').read_bytes()
result=[]
for index,(sig,code) in enumerate([(11,0xc0000005),(4,0xc000001d),(8,0xc000008e),(8,0xc0000090)]):
 calls=[]
 @c.CFUNCTYPE(None,c.c_int,c.c_int)
 def handler(s,t):calls.append((s,t if s==8 else 0))
 old=a.signal(sig,handler)
 assert old!=c.c_void_p(-1).value
 try:
    for event in (0x61230000+seed[index],0xe06d7363,code):
        records[0]=event
        result.extend([a._seh_filter_dll(event,pointers),len(calls)])
        if event!=code:result.extend([a._seh_filter_exe(event,pointers),len(calls)])
    result.extend([a._seh_filter_exe(code,pointers),len(calls),*calls[0]])
    result.extend([a._seh_filter_exe(code,pointers),len(calls)])
    result.append(int(not a.signal(sig,1)))
    result.extend([a._seh_filter_dll(code,pointers),a._seh_filter_exe(code,pointers),a._seh_filter_exe(code,pointers),len(calls)])
    result.append(int(a.signal(sig,0)==1))
    result.extend([a._seh_filter_dll(code,pointers),a._seh_filter_exe(code,pointers)])
 finally:a.signal(sig,old)
print(result)
p=w/'expected.json'
if p.exists():assert result==json.loads(p.read_bytes())
else:p.write_text(json.dumps(result,indent=2))
