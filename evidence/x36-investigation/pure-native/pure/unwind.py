from pathlib import Path
import tempfile,subprocess,struct,json
w=Path(__file__).parent.resolve()
kits=Path("C:/Program Files (x86)/Windows Kits/10/Lib/10.0.22621.0/um")
rows={}
for arch in ('x86','x64'):
 with tempfile.TemporaryDirectory() as d:
  exe=Path(d)/'fp.exe'
  obj=Path(d)/'fp.obj'
  subprocess.run(['clang','--target='+('i686' if arch=='x86' else 'x86_64')+'-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-msse2','-O2','-funwind-tables','-c',w/'vector.c','-o',obj],check=True)
  subprocess.run(['lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/out:'+str(exe),obj,kits/arch/'kernel32.lib'],check=True)
  run=subprocess.run([exe],timeout=15,creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True)
  rows[arch]=dict(status=run.returncode&0xffffffff,stderr=run.stderr.decode('ascii'),exports=list(struct.unpack('<'+str(len(run.stdout)//4)+'I',run.stdout)))
  print(arch,rows[arch],flush=True)
(w/'unwind.json').write_text(json.dumps(rows,indent=2)+'\n')

