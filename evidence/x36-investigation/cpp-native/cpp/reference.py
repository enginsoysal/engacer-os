from pathlib import Path
import tempfile,subprocess,struct,json
w=Path(__file__).parent.resolve()
kits=Path("C:/Program Files (x86)/Windows Kits/10/Lib/10.0.22621.0/um")
rows={}
for arch in ('x86','x64'):
 with tempfile.TemporaryDirectory() as d:
  exe=Path(d)/'cpp.exe'
  tool=arch=='x86'
  target='--target='+('i686' if tool else 'x86_64')+'-pc-windows-msvc'
  flags=[target,'-ffreestanding','-fno-builtin','-fno-stack-protector','-O1']
  for n,switches in [('runner.c',['-DHOST']),('type.cpp',['-fno-rtti','-fno-exceptions','-fno-sized-deallocation']),('test.cpp',['-fms-compatibility-version=19.30','-fexceptions','-fcxx-exceptions'])]:
    subprocess.run(['clang',*flags,*switches,'-c',w/n,'-o',Path(d)/(n+'.obj')],check=True)
  defs=Path(d)/'crt.def'
  defs.write_text('LIBRARY msvcrt.dll\nEXPORTS\n__CxxFrameHandler3\n_CxxThrowException'+('@8' if tool else '')+'\n')
  lib=Path(d)/'crt.lib'
  subprocess.run(['llvm-dlltool','--kill-at','-m','i386' if tool else 'i386:x86-64','-d',defs,'-l',lib],check=True)
  subprocess.run(['lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/out:'+str(exe),*Path(d).glob('*.obj'),lib,kits/arch/'kernel32.lib'],check=True)
  result=subprocess.run([exe],stdout=subprocess.PIPE,timeout=10)
  b=result.stdout
  if result.returncode:
    rows[arch]=dict(exit_code=hex(result.returncode&0xffffffff),output_bytes=len(b))
    print(arch,rows[arch],flush=True)
    continue
  rows[arch]=list(struct.unpack('<27I',b))
  print(arch,rows[arch],flush=True)
(w/'host.json').write_text(json.dumps(rows,indent=2)+'\n')
