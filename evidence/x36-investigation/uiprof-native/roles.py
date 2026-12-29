"""Host only. No account is created or granted a role. Run at repo root."""
from pathlib import Path
import tempfile,subprocess
src=Path('include/engine/windows8.h').read_bytes()
before=b'return (groups&bit)!=0;'
if src.count(before)!=1: raise ValueError('membership predicate changed')
cases=[None,b'return 0;',b'return 1;',b'return (groups&2)!=0;',b'return (groups&8)!=0;',b'return (groups|bit)!=0;']
with tempfile.TemporaryDirectory() as d:
 p=Path(d)
 for i,body in enumerate(cases):
  (p/'candidate.h').write_bytes(src if body is None else src.replace(before,body))
  (p/'roles.c').write_text(r"""
#include "candidate.h"
int main(void){
 unsigned failures=0;
 for(unsigned mask=0;mask<256;mask++)
  for(unsigned group=0;group<1024;group++){
   int answer=w8_builtin_member36(mask,group);
   int expected=group==544?((mask>>3)&1):group==545?((mask>>1)&1):0;
   failures+=(answer!=expected);
  }
 return failures?1:0;
}
""")
  exe=p/'roles.exe'
  subprocess.run(['clang','-Iinclude','-DENGINE_M14','-O1',str(p/'roles.c'),'-o',str(exe)],check=True)
  code=subprocess.run([str(exe)]).returncode
  if code!=int(bool(i)): raise ValueError((i,code))
  print('262144 cases', 'production passed' if not i else 'rejected '+body.decode())
