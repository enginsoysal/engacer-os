from pathlib import Path
import tempfile,subprocess,json,platform,hashlib
source=Path(__file__).parent/'winref.c'
results=[]
with tempfile.TemporaryDirectory() as d:
    tmp=Path(d)
    def run(*cmd):subprocess.run(cmd,cwd=tmp,check=True)
    for bits in (32,64):
        names='ExitProcess@4 SetErrorMode@4 GetCurrentProcess@0 GetExitCodeProcess@8 SetLastError@4 GetLastError@0'.split()
        if bits==64:names=[n.split('@')[0] for n in names]
        (tmp/'win.def').write_text('LIBRARY KERNEL32.dll\nEXPORTS\n'+'\n'.join(names)+'\n')
        run('llvm-dlltool','--kill-at','-m','i386' if bits==32 else 'i386:x86-64','-d','win.def','-l','win.lib')
        for mode,desc in enumerate(('current','null-output','null-handle')):
            run('clang','--target='+('i686' if bits==32 else 'x86_64')+'-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Werror','-O1','-DMODE='+str(mode),'-c',str(source.resolve()),'-o','win.obj')
            run('lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0','/out:measure.exe','win.obj','win.lib')
            path=tmp/'measure.exe'
            p=subprocess.run([path],cwd=tmp,timeout=15)
            results.append(dict(bits=bits,mode=desc,child_status=hex(p.returncode&0xffffffff),sha256=hashlib.sha256(path.read_bytes()).hexdigest()))
print(json.dumps(dict(system=platform.version(),results=results),indent=2))

