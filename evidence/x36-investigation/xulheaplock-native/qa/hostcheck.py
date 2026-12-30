from ctypes import *
from threading import Event,Thread
from pathlib import Path
import json
k=WinDLL("kernel32",use_last_error=True)
for name,args in dict(HeapCreate=[c_uint,c_size_t,c_size_t],HeapLock=[c_size_t],HeapUnlock=[c_size_t],HeapDestroy=[c_size_t],HeapAlloc=[c_size_t,c_uint,c_size_t],HeapFree=[c_size_t,c_uint,c_size_t]).items():
    f=getattr(k,name);f.restype=c_size_t if name in ['HeapCreate','HeapAlloc'] else c_int;f.argtypes=args
a,b=k.HeapCreate(0,65536,0),k.HeapCreate(0,65536,0)
assert a and b and a!=b
ready,done=Event(),Event()
result={}
def worker():
    p=k.HeapAlloc(b,8,128)
    result['independent']=bool(p and k.HeapFree(b,0,p))
    ready.set()
    p=k.HeapAlloc(a,8,128)
    result['after']=bool(p and k.HeapFree(a,0,p))
    done.set()
t=Thread(target=worker,daemon=True)
assert k.HeapLock(a)
assert k.HeapLock(a)
try:
    t.start()
    result['ready']=ready.wait(2)
    result['two']=done.wait(.14)
finally:
    assert k.HeapUnlock(a)
    result['one']=done.wait(.18)
    assert k.HeapUnlock(a)
result['released']=done.wait(4)
t.join(4)
assert not t.is_alive() and k.HeapDestroy(a) and k.HeapDestroy(b)
print(result)
(Path(__file__).parent/'hostcheck.json').write_text(json.dumps(result,indent=2))

