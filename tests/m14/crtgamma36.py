from pathlib import Path
import ctypes as c,random,subprocess,sys
sys.path.insert(0,str(Path('tools/build').resolve()))
from m1 import pinned_tools
t=pinned_tools()
out=Path('build/gamma36')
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

cases=[r.uniform(-600,800) for _ in range(12000)]
cases.extend([0.,-0.,-1.,-2.,1.,2.,3.,5e-324,-5e-324,1e-12,1e15,1e100,1e300,math.inf,-math.inf,math.nan])
cases.extend(math.nextafter(float(i),direction) for i in range(-128,4) for direction in [-math.inf,math.inf])
for ref,test,t,tolerance in [(u.lgamma,own.crt_lgamma36,c.c_double,1e-12),(u.lgammaf,own.crt_lgammaf36,c.c_float,2e-6)]:
 for f in [ref,test]:f.argtypes=[t];f.restype=t
 maximum=0;windows_differences=0
 for x in cases:
  a=ref(x);b=test(x)
  if t is c.c_float:x=c.c_float(x).value
  if math.isfinite(x) and not (x<=0 and x.is_integer()):
   try:independent=t(math.lgamma(x)).value
   except OverflowError:independent=math.inf
   if a!=independent and (not math.isfinite(a) or abs(a-independent)>tolerance*max(1.0,abs(independent))):windows_differences+=1
   a=independent
  if (math.isnan(a) and math.isnan(b)) or a==b:continue
  if not math.isfinite(a) or not math.isfinite(b):raise ValueError((x,a,b))
  diff=abs(a-b)/max(1.0,abs(a))
  if diff>tolerance:raise ValueError((x,a,b,diff))
  maximum=max(maximum,diff)
 print(t.__name__,len(cases),'maximum scaled error',maximum,'Windows deviations from independent reference',windows_differences)
