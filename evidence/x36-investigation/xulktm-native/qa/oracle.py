from pathlib import Path
w=Path(__file__).parent
import subprocess as S,sys,tempfile,ctypes as C,json
def run(*a):S.run([str(x) for x in a],check=True)
if len(sys.argv)>1:
 lib=C.CDLL(sys.argv[1])
 lib.run.restype=C.POINTER(C.c_uint)
 a=lib.run()
 assert a[511]>50
 out=list(a[:512]);print(out[:100],out[511])
 ref=w/'expected.json'
 if ref.exists():assert out==json.loads(ref.read_bytes())
 else:ref.write_text(json.dumps(out))
else:
 with tempfile.TemporaryDirectory() as d:
    p=Path(d);libs=[]
    for name,fn in [('KTMW32','CreateTransaction CommitTransaction GetTransactionInformation GetTransactionId RollbackTransaction'),('KERNEL32','Sleep GetLastError SetLastError CloseHandle')]:
        f=p/(name+'.def');f.write_text('LIBRARY '+name+'.dll\nEXPORTS\n'+'\n'.join(fn.split())+'\n')
        libs.append(f.with_suffix('.lib'))
        run('llvm-dlltool','-m','i386:x86-64','-d',f,'-l',libs[-1])
    run('clang','--target=x86_64-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-Werror','-O2','-DHOST','-c',w/'probe.c','-o',p/'host.obj')
    run('lld-link','/dll','/noentry','/nodefaultlib','/out:'+str(p/'probe.dll'),p/'host.obj',*libs)
    run(sys.executable,'-B',Path(__file__).resolve(),p/'probe.dll')

