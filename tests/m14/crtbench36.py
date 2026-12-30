from pathlib import Path
import ctypes as c,random,subprocess,sys
sys.path.insert(0,str(Path('tools/build').resolve()))
from m1 import pinned_tools
t=pinned_tools()
out=Path('build/crt36')
out.mkdir(exist_ok=True)
src=out/'probe.c'
src.write_text(r'''
#include <stdint.h>
#include <stddef.h>
#define MS __declspec(dllexport)
static int err;
static int *f__errno(void){return &err;}
void *memcpy(void *d,const void *s,size_t n){for(size_t i=0;i<n;++i)((char*)d)[i]=((char*)s)[i];return d;}
void *memset(void *d,int ch,size_t n){for(size_t i=0;i<n;++i)((char*)d)[i]=(char)ch;return d;}
#define static
#include "crt-output36.inc"
''')
subprocess.run([t['clang'],'--target=x86_64-pc-windows-msvc','-I','user/windows8','-O2','-Wall','-Werror','-ffreestanding','-fno-builtin','-fno-stack-protector','-c',src,'-o',out/'probe.obj'],check=True)
subprocess.run([t['lld-link'],'/dll','/noentry','/nodefaultlib','/out:'+str(out/'probe.dll'),out/'probe.obj'],check=True)
own=c.CDLL(str((out/'probe.dll').resolve()))
u=c.CDLL('ucrtbase')
r=random.Random(3849773)
n=bad=0
for secure in [0,1]:
 a=getattr(own,'crt_vsprintf_s36' if secure else 'crt_vsprintf36')
 b=getattr(u,'__stdio_common_vsprintf_s' if secure else '__stdio_common_vsprintf')
 for f in [a,b]:f.argtypes=[c.c_ulonglong,c.c_void_p,c.c_size_t,c.c_char_p,c.c_void_p,c.c_void_p]
 for fmt in [b'%+08d',b'%#06X',b'%#x',b'%.0d',b'%.0o',b'%#o',b'%lld',b'%I64u',b'%hhd',b'%hd',b'%zu',b'%-16d',b'%p',b'%c',b'%06.3d',b'% 8u',b'%li',b'%*.*d',b'%14.4s',b'%s %%']:
  for j in range(20):
   s=c.create_string_buffer(b'Engacer'+b'x'*j)
   v=r.getrandbits(64) if j else 0
   args=(c.c_uint64*3)(c.addressof(s) if b's' in fmt else (17 if b'*' in fmt else v),7,v)
   for cap in ([128] if secure else [1,5,11,128]):
    for flag in ([0,32] if secure else [0,1,2,34]):
     vals=[]
     for f in [a,b]:
      dst=c.create_string_buffer(b'?'*130)
      vals.append((f(flag,dst,cap,fmt,None,args),dst.raw))
     n+=1
     if vals[0]!=vals[1]:
      if bad<5:print(fmt,cap,flag,v,[(x,y[:22]) for x,y in vals])
      bad+=1
print(n,bad)
if bad:raise SystemExit(1)
