"""Run from the root of the Windows build checkout after codepage147_host.py."""
import ctypes as c,hashlib,json,random,subprocess,sys
from pathlib import Path
w=Path('build/m14-native/stage7/codepage-host')
def require(ok,why):
    if not ok: raise ValueError(why)
win=c.WinDLL('kernel32',use_last_error=True).WideCharToMultiByte
own=c.CDLL(str((w/'codec.dll').resolve()))
sig=[c.c_uint,c.c_uint,c.c_void_p,c.c_int,c.c_void_p,c.c_int,c.c_void_p,c.c_void_p]
for f in (win,own.wc147):f.argtypes=sig
def run(f,words,flags,cap):
    src=(c.c_uint16*len(words))(*words)
    out=(c.c_ubyte*(cap+2))(*([0xb5]*(cap+2)))
    n=f(65001,flags,src,len(words),c.byref(out,1) if cap else None,cap,None,None)
    err=0 if n else c.get_last_error() if f is win else own.error_get147()
    require(out[0]==out[-1]==0xb5 and list(src)==words,'unexpected write')
    return n,err,bytes(out[1:1+n]) if cap else b''
rng=random.Random(361)
samples=[[0xd800],[0xdc00],[0xd800,0xd801,0xdc00],[0xfffd],[0x41,0,0x42]]
for i in range(1000):
    samples.append([rng.choice([0,0xd800,0xdc00,0xdfff,0xdbff,rng.randrange(65536)]) for j in range(1+i%18)])
total=0
for units in samples:
    for flags in (0,128):
        needed=run(win,units,flags,0)[0]
        for cap in sorted({0,needed,max(0,needed-1),len(units)*3}):
            ref=run(win,units,flags,cap)
            result=run(own.wc147,units,flags,cap)
            require(result==ref,(units,flags,cap,result,ref))
            total+=1
print(json.dumps(dict(samples=len(samples),comparisons=total,seed=361,provider=hashlib.sha256(Path('user/windows8/codepage147.inc').read_bytes()).hexdigest(),build=hashlib.sha256((w/'codec.dll').read_bytes()).hexdigest()),indent=2))
