from pathlib import Path
import tempfile,subprocess,secrets,hashlib,json,sys,zipfile
import msilib as m
from msilib import schema
source=Path(__file__).resolve().parent
w=source/sys.argv[1]
assert w.name in ('no32','ok32')
def run(*a,**kw):return subprocess.run(list(map(str,a)),check=True,**kw)
def sha(b):return hashlib.sha256(b).hexdigest()
def build(tmp,exe,seed):
    defs=tmp/'imports.def'
    lib=tmp/'imports.lib'
    obj=tmp/'peer.obj'
    tool=True
    names='GetExitCodeProcess@8 ExitProcess@4 GetCurrentProcessId@0 WriteFile@20 ReadFile@20 CreateFileW@28 CloseHandle@4 GetLastError@0 SetLastError@4 GetCurrentThreadId@0 LoadLibraryA@4 GetProcAddress@8 FreeLibrary@4 CreateThread@24 GetExitCodeThread@8 WaitForSingleObject@8 CreateFileA@28 AreFileApisANSI@0 GetACP@0 GetOEMCP@0 GetModuleFileNameW@12 GetModuleFileNameA@12 SetFileApisToOEM@0 GetStdHandle@4 GetTickCount@0 SetEvent@4 ResetEvent@4 Sleep@4'.split()
    if not tool:names=[n.split('@')[0] for n in names]
    defs.write_text('LIBRARY KERNEL32.dll\nEXPORTS\n'+'\n'.join(names)+'\n')
    run('llvm-dlltool','--kill-at','-m','i386' if tool else 'i386:x86-64','-d',defs,'-l',lib)
    ordlib=tmp/'controls.lib'
    ctl=tmp/'controls.def'
    ctl.write_text('LIBRARY COMCTL32.dll\nEXPORTS\n'+('InitCommonControls@0' if tool else 'InitCommonControls')+' @17 NONAME\n')
    run('llvm-dlltool','--kill-at','-m','i386' if tool else 'i386:x86-64','-d',ctl,'-l',ordlib)
    run('clang','--target='+('i686' if tool else 'x86_64')+'-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-Werror','-O2','-c','-DCHILD='+str(int(exe.name=='child.exe')),'-I'+str(tmp),source/('payload.c' if exe.name=='payload.exe' else 'probe.c'),'-o',obj)
    run('lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0',*(['/fixed','/base:0x400000'] if tool else ['/fixed','/base:0x140000000']),'/out:'+str(exe),obj,lib,ordlib)


def package(tmp,name,seed,seven):
    tool=True

    engine=tmp/'xfrqa.exe'
    build(tmp,tmp/'payload.exe',seed)
    payload=(tmp/'payload.exe').read_bytes() if w.name=='ok32' else b'MZ'+ bytes([7])*2046
    (tmp/'payload.h').write_text(','.join(str(i) for i in payload))
    build(tmp,engine,seed)
    info=subprocess.check_output(['llvm-readobj','--coff-imports','--file-headers',engine],cwd=tmp,text=True)
    (w/'headers.log').write_text(info.replace(str(tmp),'TMP'))
    data=engine.read_bytes()
    (w/'rebuild.log').write_text(sha(data)+'\n')
    product=m.gen_uuid()
    dst=w/'inputs';dst.mkdir(exist_ok=True)
    package=dst/(name+'.msi')
    db=m.init_database(str(package),schema,'QAReceipt',product,'1.2.3','Local QA')
    arch='x64;1033'
    info=db.GetSummaryInformation(2)
    info.SetProperty(m.PID_CODEPAGE,1252)
    info.SetProperty(m.PID_TEMPLATE,arch)
    info.Persist()
    del info
    m.add_data(db,'Binary',[('SetupImage',m.Binary(str(engine)))])
    m.add_data(db,'CustomAction',[('QAReceiptLaunch',3074,'SetupImage','/S')])
    m.add_data(db,'InstallExecuteSequence',[(k,'NOT Installed' if k=='QAReceiptLaunch' else None,n) for k,n in [
        ('CostInitialize',800),('FileCost',900),('CostFinalize',1000),('InstallValidate',1400),
        ('InstallInitialize',1500),('QAReceiptLaunch',4001),('InstallFinalize',6600)]])
    db.Commit()
    del db
    return dict(product=product,arch=arch,files={},helper_sha=sha(data),payload_bytes=len(payload),payload_sha=sha(payload),sha256=sha(package.read_bytes()))

if __name__=='__main__':
    if not __debug__ or not m.AMD64:raise RuntimeError('Python 3.12 AMD64')
    w.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory() as d:
        case=package(Path(d),'xfrqa',0,'C:/Program Files/7-Zip/7z.exe')
    block=(source/"challenge.bin").read_bytes()
    (w/'inputs'/'challenge.bin').write_bytes(block)
    (w/'fixtures.json').write_text(json.dumps(dict(xfrqa=case,challenge=sha(block)),indent=2)+'\n')
