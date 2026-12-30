from pathlib import Path
import ctypes as c,random,subprocess,sys
sys.path.insert(0,str(Path('tools/build').resolve()))
from m1 import pinned_tools
t=pinned_tools()
out=Path('build/parse36')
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
cases=['','-',' .','+0','-0.00','1e+','0x','0x.','0x1.8p+2','  -InFiniTy?','nan(foo)','nan(ind)','-nan','nan(snan)','1e9999','2e-9999','5e-324','0x1p-1075','0x1.8p-1075','1.000000059604644775390625'+'0'*1000+'1','9'*1000+'e-999']
for _ in range(2500):
 digits=str(r.randrange(10**r.randrange(1,90)))
 point=r.randrange(len(digits)+1)
 cases.append(r.choice(['','-','\t+'])+digits[:point]+'.'+digits[point:]+'e'+str(r.randrange(-380,330))+'end')
 cases.append(float.hex(math.ldexp(r.random(),r.randrange(-1024,1024)))+'!')
for name,t in [('strtod',c.c_double),('strtof',c.c_float),('wcstod',c.c_double),('wcstof',c.c_float)]:
 def read(f,buf):
  f.restype=t
  f.argtypes=[c.c_void_p,c.POINTER(c.c_void_p)]
  end=c.c_void_p()
  val=f(buf,c.byref(end))
  return struct.pack('d' if t==c.c_double else 'f',val).hex(),end.value-c.addressof(buf)
 for case in cases:
  buf=c.create_unicode_buffer(case) if name.startswith('w') else c.create_string_buffer(case.encode())
  got=read(getattr(own,'crt_'+name+'36'),buf)
  expected=read(getattr(u,name),buf)
  # Exact midpoint 1 + 2^-24 followed by a positive tail. UCRT loses
  # the tail after 1000 zeroes. Check both answers explicitly.
  if case.startswith('1.000000059604644775390625') and t==c.c_float:
   if expected[0]!=got[0]:print(name,'UCRT long tie difference',expected,got)
   expected=('0100803f',expected[1])
  if got!=expected:raise AssertionError((name,case[:50],got,expected))
 print(name,len(cases))
