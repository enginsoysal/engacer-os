from pathlib import Path
import ctypes as c,random,subprocess,sys
sys.path.insert(0,str(Path('tools/build').resolve()))
from m1 import pinned_tools
t=pinned_tools()
out=Path('build/int36')
out.mkdir(exist_ok=True)
src=out/'probe.c'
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
#include "crt-int36.inc"
''')
subprocess.run([t['clang'],'--target=x86_64-pc-windows-msvc','-I','user/windows8','-O2','-Wall','-Werror','-ffreestanding','-fno-builtin','-fno-stack-protector','-c',src,'-o',out/'probe.obj'],check=True)
subprocess.run([t['lld-link'],'/dll','/noentry','/nodefaultlib','/out:'+str(out/'probe.dll'),out/'probe.obj'],check=True)
own=c.CDLL(str((out/'probe.dll').resolve()))
u=c.CDLL('ucrtbase')
u.setlocale.restype=c.c_char_p
if u.setlocale(0,b'C')!=b'C':raise RuntimeError('C locale')

import struct,math
r=random.Random(3849773)
u._errno.restype=c.POINTER(c.c_int)
err=c.c_int.in_dll(own,'err')
hosterr=u._errno().contents
cases=[b'',b' ',b' +',b'-0x',b'0xg',b'0778',b'0b11',b'2147483648',b'-2147483649',b'18446744073709551615',b'18446744073709551616',b'-18446744073709551616',b'9'*1200+b'!']
for i in range(500):
 cases.append(r.choice([b' ',b'\t-',b'+',b'0x'])+bytes(r.choices(b'0123456789aBcDeFGHIjklmnOPqrstuvWXYzzz',k=r.randrange(1,80)))+b'?')
for name,native,t in [('strtol','crt_strtol36',c.c_int32),('_strtoui64','crt_strtoui6436',c.c_uint64),('atoi','crt_atoi36',c.c_int),('wcstoul','crt_wcstoul36',c.c_uint32)]:
 def read(f,buf,base,e):
  f.restype=t
  end=c.c_void_p()
  e.value=0
  if name=='atoi':return f(buf),e.value
  value=f(buf,c.byref(end),base)
  return value,e.value,end.value-c.addressof(buf)
 n=0
 inputs=cases
 if name=='wcstoul':
  inputs=[v.decode() for v in cases]+['１２','١٢','-4294967296','4294967295','۰x۱۲','१२३४','2.3','  𐐀']
 for case in inputs:
  buf=c.create_unicode_buffer(case) if name=='wcstoul' else c.create_string_buffer(case)
  for base in ([10] if name=='atoi' else [0,*range(2,37)]):
   got=read(getattr(own,native),buf,base,err)
   expected=read(getattr(u,name),buf,base,hosterr)
   if got!=expected:raise AssertionError((name,case[:50],base,got,expected))
   n+=1
 print(name,n)
