"""Windows-only host comparison for the shared native AMD64 implementation."""
import ctypes as c,random,tempfile,subprocess
from pathlib import Path
src=Path('user/windows8/userformat36.inc').read_text('utf8')
u=c.CDLL('user32')
with tempfile.TemporaryDirectory() as d:
 p=Path(d)
 for mutate in [False,True]:
  s=src.replace('if(!left&&zero&&width>body+prefix)','if(0)') if mutate else src
  s=s.replace('static int USER_VAR36','__declspec(dllexport) int USER_VAR36')
  (p/'test.c').write_text('#include <stdint.h>\n#define MS __attribute__((ms_abi))\nstatic void last8(unsigned code){(void)code;}\n'+s)
  dll=p/('altered.dll' if mutate else 'native.dll')
  subprocess.run(['clang','-O2','-shared','test.c','-o',dll.name],cwd=p,check=True)
  guest=c.CDLL(str(dll))
  rng=random.Random(360119)
  n=bad=0
  for i in range(1024):
   fmt=rng.choice(['%d','%u','%08x','%X','%04u','%I64u','%I64d','%i','%#x','%012X','%08d','%.8u'])
   val=c.c_uint64(rng.getrandbits(64))
   for w in [False,True]:
    t=fmt if w else fmt.encode()
    args=(t,val)
    make=c.create_unicode_buffer if w else c.create_string_buffer
    a,b=make(1024),make(1024)
    win=u.wsprintfW if w else u.wsprintfA
    eng=guest.f_wsprintfW if w else guest.f_wsprintfA
    expected=win(a,*args)
    result=eng(b,*args)
    n+=1
    if (expected,a.value)!=(result,b.value):
     bad+=1
     if bad<4:print('difference',t,val.value,expected,a.value,result,b.value)
  print('mutated',mutate,'cases',n,'different',bad)
  import _ctypes
  _ctypes.FreeLibrary(guest._handle)
  if bool(bad)!=mutate:raise RuntimeError('unexpected comparison result')

