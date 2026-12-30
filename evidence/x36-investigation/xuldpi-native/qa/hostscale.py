from pathlib import Path
import ctypes as C,json
f=C.WinDLL('shcore').GetScaleFactorForMonitor
f.argtypes=[C.c_void_p,C.POINTER(C.c_uint)]
out=[]
for handle in (0,1,0xdead):
    p=C.c_uint(0xbdea0fe1)
    out.append([handle,f(handle,C.byref(p))&0xffffffff,p.value])
print(out)
w=Path(__file__).parent
if not (w/'hostscale.json').exists():(w/'hostscale.json').write_text(json.dumps(out))
