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
  rows[arch]=list(struct.unpack('<'+str(len(b)//4)+'I',b))
  if arch=='x86':
   t=rows[arch]
   frames=[]
   for j in (0,16):
    x=t[j:j+16]
    frames.append([x[4]-x[0],x[5]-x[0],x[7]-x[0],x[8]==x[2],x[9]==x[3],x[10],x[11]==x[1],x[6]==x[12]])
   rows[arch]=dict(frames=frames,nested=t[16:19]==[t[4],t[5],t[7]],restored=t[32:35]==t[16:19] and t[36:39]==t[:3])
print(rows)
(w/'host.json').write_text(json.dumps(rows,indent=2)+'\n')
