from pathlib import Path
import ctypes as c,random,subprocess,sys
sys.path.insert(0,str(Path('tools/build').resolve()))
from m1 import pinned_tools
t=pinned_tools()
out=Path('build/fp36')
out.mkdir(exist_ok=True)
src=out/'probe.c'
src.write_text(r'''
#include <stdint.h>
#include <stddef.h>
typedef uint16_t WCHAR;
typedef struct {int kind;const char *name;double argument,other,result;} math_error36;
static uint64_t matherr8;
#define MS __declspec(dllexport)
static int err;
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
def bits(v):return struct.unpack('<Q',struct.pack('<d',v))[0]
for f in [u.pow,own.crt_pow36]:
 f.argtypes=[c.c_double,c.c_double];f.restype=c.c_double
cases=[(r.uniform(.001,20),r.uniform(-50,50)) for _ in range(5000)]
cases.extend((a,b) for a in [-0.,0.,1.,-1.,2.,-2.,5e-324,1e308,-math.inf,math.inf,math.nan] for b in [-math.inf,-1024,-1.5,-1,-0.,.5,1,3,1024,math.inf,math.nan])
maximum=0
for x,y in cases:
 a=u.pow(x,y);b=own.crt_pow36(x,y)
 if math.isnan(a) and math.isnan(b):continue
 d=abs(bits(a)-bits(b))
 if d>2:raise ValueError((x,y,a,b,d))
 maximum=max(maximum,d)
print('Host power cases',len(cases),'maximum ULP difference',maximum)
