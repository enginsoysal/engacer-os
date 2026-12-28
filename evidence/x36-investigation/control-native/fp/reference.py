from pathlib import Path
import tempfile,subprocess,struct,json
w=Path(__file__).parent.resolve()
kits=Path("C:/Program Files (x86)/Windows Kits/10/Lib/10.0.22621.0/um")
rows={}
for arch in ('x86','x64'):
 with tempfile.TemporaryDirectory() as d:
  exe=Path(d)/'fp.exe'
  obj=Path(d)/'fp.obj'
  subprocess.run(['clang','--target='+('i686' if arch=='x86' else 'x86_64')+'-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-msse2','-O2','-c',w/'reference.c','-o',obj],check=True)
  subprocess.run(['lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/out:'+str(exe),obj,kits/arch/'kernel32.lib'],check=True)
  b=subprocess.check_output([exe])
  rows[arch]=list(struct.iter_unpack('<5I4iI',b))
  for r in rows[arch]:print(arch,*(hex(v) for v in r[:5]),*r[5:9],hex(r[-1]))
(w/'host.json').write_text(json.dumps(rows,indent=2)+'\n')
