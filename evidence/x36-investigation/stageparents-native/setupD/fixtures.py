from pathlib import Path
import tempfile,subprocess,secrets,hashlib,json,sys,zipfile
import msilib as m
from msilib import schema
source=Path(__file__).resolve().parent
w=source/sys.argv[1]
assert w.name in ('anc32','anc64')
def run(*a,**kw):return subprocess.run(list(map(str,a)),check=True,**kw)
def sha(b):return hashlib.sha256(b).hexdigest()
def build(tmp,exe,seed):
    defs=tmp/'imports.def'
    lib=tmp/'imports.lib'
    obj=tmp/'peer.obj'
    tool=w.name=='anc32'
    names='ExitProcess@4 GetCurrentProcessId@0 WriteFile@20 ReadFile@20 CreateFileW@28 CloseHandle@4 GetLastError@0 SetLastError@4 GetCurrentThreadId@0 LoadLibraryA@4 GetProcAddress@8 FreeLibrary@4 CreateThread@24 GetExitCodeThread@8 WaitForSingleObject@8 CreateFileA@28 AreFileApisANSI@0 GetACP@0 GetOEMCP@0 GetModuleFileNameW@12 GetModuleFileNameA@12 SetFileApisToOEM@0 GetStdHandle@4 GetTickCount@0 SetEvent@4 ResetEvent@4 Sleep@4'.split()
    if not tool:names=[n.split('@')[0] for n in names]
    defs.write_text('LIBRARY KERNEL32.dll\nEXPORTS\n'+'\n'.join(names)+'\n')
    run('llvm-dlltool','--kill-at','-m','i386' if tool else 'i386:x86-64','-d',defs,'-l',lib)
    ordlib=tmp/'controls.lib'
    ctl=tmp/'controls.def'
    ctl.write_text('LIBRARY COMCTL32.dll\nEXPORTS\n'+('InitCommonControls@0' if tool else 'InitCommonControls')+' @17 NONAME\n')
    run('llvm-dlltool','--kill-at','-m','i386' if tool else 'i386:x86-64','-d',ctl,'-l',ordlib)
    run('clang','--target='+('i686' if tool else 'x86_64')+'-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-Werror','-O2','-c',source/'probe.c','-o',obj)
    run('lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0',*(['/fixed','/base:0x400000'] if tool else ['/fixed','/base:0x140000000']),'/out:'+str(exe),obj,lib,ordlib)



w.mkdir(exist_ok=True)
dst=w/'inputs';dst.mkdir(exist_ok=True)
block=(source/'challenge.bin').read_bytes()
assert (source/'seed.h').read_text().strip()==','.join(str(i) for i in block)
(dst/'challenge.bin').write_bytes(block)
with tempfile.TemporaryDirectory() as root:
    tmp=Path(root)
    exe=tmp/'ancqa.exe'
    build(tmp,exe,block)
    info=subprocess.check_output(['llvm-readobj','--coff-imports','--coff-exports','--file-headers',exe],cwd=tmp,text=True)
    (w/'headers.log').write_text(info.replace(str(tmp),'TMP'))
    data=exe.read_bytes()
    (w/'fixtures.json').write_text(json.dumps(dict(ancqa=dict(product='',sha256=sha(data)),challenge=sha(block)),indent=2))
    (dst/'ancqa.exe').write_bytes(data)
    (w/'rebuild.log').write_text(sha(data)+'\n')
