from pathlib import Path
import ctypes as c,random,subprocess,sys
sys.path.insert(0,str(Path('tools/build').resolve()))
from m1 import pinned_tools
t=pinned_tools()
out=Path('build/lt36')
out.mkdir(exist_ok=True)
src=out/'probe.c'
units=Path('user/windows8/crt-strings1413.inc').read_text()
part=units[:units.index('}',units.index('static int crt_string_error1413'))+1]+units[units.index('static unsigned crt_unsigned_digits1413'):units.index('static char *MS f__ultoa')]
src.write_text(r'''
#include <stdint.h>
#include <stddef.h>
typedef uint16_t WCHAR;
#define MS __declspec(dllexport)
MS int err;
static int *f__errno(void){return &err;}
void *memcpy(void *d,const void *s,size_t n){for(size_t i=0;i<n;++i)((char*)d)[i]=((char*)s)[i];return d;}
void *memset(void *d,int ch,size_t n){for(size_t i=0;i<n;++i)((char*)d)[i]=(char)ch;return d;}
#define static
int _fltused=1;
''' + part + r'''''')
subprocess.run([t['clang'],'--target=x86_64-pc-windows-msvc','-I','user/windows8','-O2','-Wall','-Werror','-ffreestanding','-fno-builtin','-fno-stack-protector','-c',src,'-o',out/'probe.obj'],check=True)
subprocess.run([t['lld-link'],'/dll','/noentry','/nodefaultlib','/out:'+str(out/'probe.dll'),out/'probe.obj'],check=True)
own=c.CDLL(str((out/'probe.dll').resolve()))
u=c.CDLL('ucrtbase')

import struct,math
r=random.Random(3849773)
u._errno.restype=c.POINTER(c.c_int)
err=c.c_int.in_dll(own,'err')
hosterr=u._errno().contents
P=c.c_void_p
S=c.c_size_t
handler=u._set_thread_local_invalid_parameter_handler
handler.argtypes=[P]
handler.restype=P
ignore=c.CFUNCTYPE(None,P,P,P,c.c_uint,S)(lambda *x:None)
prior=handler(ignore)
def call(f,e):
 buf=(c.c_ubyte*37)(*([175]*37))
 e.value=0
 result=f(value,c.byref(buf,1),S(cap),base)
 return result,e.value,bytes(buf)
n=0
try:
 for value in [-2147483648,-1,0,1,2147483647]+[r.randint(-2147483648,2147483647) for _ in range(18)]:
  for base in range(2,37):
   for cap in range(36):
    got=call(own.f__itoa_s,err)
    expected=call(u._ltoa_s,hosterr)
    if got!=expected:raise AssertionError((value,base,cap,got,expected))
    n+=1
finally:handler(prior)
print('Integer formatting including whole buffer',n)
