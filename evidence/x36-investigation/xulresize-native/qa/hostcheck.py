from ctypes import *
import json
from pathlib import Path
w=Path(__file__).parent
k=WinDLL("kernel32",use_last_error=True)
for name,rest,args in [('GlobalAlloc',c_size_t,[c_uint,c_size_t]),('GlobalFree',c_size_t,[c_size_t]),('GlobalSize',c_size_t,[c_size_t]),('GlobalFlags',c_uint,[c_size_t]),('GlobalHandle',c_size_t,[c_size_t]),('GlobalLock',c_size_t,[c_size_t]),('GlobalUnlock',c_int,[c_size_t]),('GlobalReAlloc',c_size_t,[c_size_t,c_size_t,c_uint])]:
 f=getattr(k,name);f.restype=rest;f.argtypes=args
results=[]
for flags in (66,64):
 a=k.GlobalAlloc(flags,512)
 p=k.GlobalLock(a);assert p
 memset(p,188,512)
 original=k.GlobalSize(a)
 record={'initial':original,'flags':k.GlobalFlags(a)}
 k.GlobalUnlock(a)
 b=k.GlobalReAlloc(a,131071,66)
 assert b
 q=k.GlobalLock(b)
 assert q
 record.update(identity=b==a,alias=q==b,moved=p!=q,handle=k.GlobalHandle(q)==b,zero=not any(string_at(q+original,131071-original)),preserved=string_at(q,512)==b'\xbc'*512)
 k.GlobalUnlock(b)
 small=k.GlobalReAlloc(b,231,2)
 assert small
 if flags==66:
    d=k.GlobalReAlloc(small,0,2)
    assert d
    record.update(discard=d==small,flags_after_discard=k.GlobalFlags(d),size_after_discard=k.GlobalSize(d))
    set_last_error(0)
    assert not k.GlobalLock(d)
    record.update(lockerr=get_last_error())
    small=k.GlobalReAlloc(d,4301,66)
    assert small
    record.update(restore=small==d)
 assert k.GlobalFree(small)==0
 results.append(record)
print(results)
(w/'hostcheck.json').write_text(json.dumps(results,indent=2))

