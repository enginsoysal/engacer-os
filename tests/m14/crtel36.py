from pathlib import Path
import ctypes as c,random,subprocess,sys
sys.path.insert(0,str(Path('tools/build').resolve()))
from m1 import pinned_tools
t=pinned_tools()
out=Path('build/el36')
out.mkdir(exist_ok=True)
src=out/'probe.c'
src.write_text(r'''
#include <stdint.h>
#include <stddef.h>
typedef uint16_t WCHAR;
typedef struct {int kind;const char *name;double argument,other,result;} math_error36;
static uint64_t matherr8;
#define MS __declspec(dllexport)
MS int err;
static int *f__errno(void){return &err;}
void *memcpy(void *d,const void *s,size_t n){for(size_t i=0;i<n;++i)((char*)d)[i]=((char*)s)[i];return d;}
void *memset(void *d,int ch,size_t n){for(size_t i=0;i<n;++i)((char*)d)[i]=(char)ch;return d;}
#define static
int _fltused=1;
#include "crt-float36.inc"
''')
subprocess.run([t['clang'],'--target=x86_64-pc-windows-msvc','-I','user/windows8','-O2','-Wall','-Werror','-ffreestanding','-fno-builtin','-fno-stack-protector','-c',src,'-o',out/'probe.obj'],check=True)
subprocess.run([t['lld-link'],'/dll','/noentry','/nodefaultlib','/out:'+str(out/'probe.dll'),out/'probe.obj'],check=True)
own=c.CDLL(str((out/'probe.dll').resolve()))
u=c.CDLL('ucrtbase')

import struct,math
r=random.Random(3849773)
u._errno.restype=c.POINTER(c.c_int)
err=c.c_int.in_dll(own,'err')
hosterr=u._errno().contents
cases=[0.,-0.,1.,-1.,math.inf,-math.inf,5e-324,-5e-324,sys.float_info.max,sys.float_info.min]
cases.extend(struct.unpack('<d',r.randbytes(8))[0] for _ in range(6000))
for name in ['ceil','floor','log10','ldexp']:
 g=getattr(own,'crt_'+name+'36')
 w=getattr(u,name)
 g.restype=w.restype=c.c_double
 maximum=0
 for v in cases:
  args=[c.c_double(v)]
  if name=='ldexp':args.append(r.randrange(-2048,2049))
  err.value=hosterr.value=0
  a=g(*args)
  b=w(*args)
  if err.value!=hosterr.value:raise AssertionError((name,v,args,err.value,hosterr.value))
  if math.isnan(a) and math.isnan(b):continue
  if struct.pack('d',a)==struct.pack('d',b):continue
  if name!='log10' or not math.isfinite(a) or not math.isfinite(b) or abs(a-b)>math.ulp(b):raise AssertionError((name,v,args,a,b))
  maximum=max(maximum,abs(a-b)/math.ulp(b))
 print(name,len(cases),maximum)
