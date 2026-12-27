"""Build disposable variants of the production codec and run the Windows comparison."""
from pathlib import Path
import tempfile,sys,subprocess as sp,hashlib
w=Path(__file__).resolve().parent
r=Path.cwd()
src=(r/'user/windows8/codepage147.inc').read_bytes()
for label,old,new in [('unchanged',b'',b''),('replace',b'v=0xfffd;',b'v=0x3f;'),('strict',b'cp==65001&&!(flags&0x80u)',b'cp==65001'),('length',b'if(capacity&&used+bytes>',b'if(capacity&&used+bytes>=')]:
 with tempfile.TemporaryDirectory() as t:
  root=Path(t)
  out=root/'build/m14-native/stage7/codepage-host'
  out.mkdir(parents=True)
  c=root/'tests/m14'
  c.mkdir(parents=True)
  u=root/'user/windows8'
  u.mkdir(parents=True)
  if old and src.count(old)!=1:raise RuntimeError('source changed')
  (u/'codepage147.inc').write_bytes(src.replace(old,new,1))
  host=(r/'tests/m14/codepage147_host.c').read_bytes().replace(b'../../user/windows8/runtime.h',b'runtime.h')
  (c/'host.c').write_bytes(host)
  sp.run(['clang','--target=x86_64-pc-windows-msvc','-O2','-Wall','-Wextra','-Werror','-DENGINE_M14','-ffreestanding','-fno-builtin','-fno-stack-protector','-mno-stack-arg-probe','-I',r/'include','-I',r/'user/windows8','-c',c/'host.c','-o',out/'codec.obj'],check=True)
  sp.run(['lld-link','/dll','/noentry','/nodefaultlib','/timestamp:0','/out:'+str(out/'codec.dll'),out/'codec.obj'],check=True)
  p=sp.run([sys.executable,'-B',w/'differential.py'],cwd=root,capture_output=True)
  if label=='unchanged':
   if p.returncode:raise RuntimeError(p.stderr)
   print(label,'matched Windows')
  else:
   if not p.returncode or b'ValueError: ([' not in p.stderr:raise RuntimeError(p.stderr)
   print(label,'detected',p.stderr.decode().splitlines()[-1])
if src!=(r/'user/windows8/codepage147.inc').read_bytes():raise RuntimeError('source changed')
