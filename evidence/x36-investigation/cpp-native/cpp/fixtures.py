from pathlib import Path
import tempfile,subprocess,secrets,hashlib,json,sys,zipfile
import msilib as m
from msilib import schema
source=Path(__file__).resolve().parent
w=source/sys.argv[1]
assert w.name in ('cxx32','cxx64','leg32','leg64')
def run(*a,**kw):return subprocess.run(list(map(str,a)),check=True,**kw)
def sha(b):return hashlib.sha256(b).hexdigest()
def build(tmp,exe,seed):
    defs=tmp/'imports.def'
    lib=tmp/'imports.lib'
    obj=tmp/'peer.obj'
    tool=w.name.endswith('32')
    names='ExitProcess@4 GetCurrentProcessId@0 WriteFile@20 ReadFile@20 CreateFileW@28 CloseHandle@4 GetLastError@0 SetLastError@4 GetCurrentThreadId@0 LoadLibraryA@4 GetProcAddress@8 FreeLibrary@4 CreateThread@24 GetExitCodeThread@8 WaitForSingleObject@8 CreateFileA@28 AreFileApisANSI@0 GetACP@0 GetOEMCP@0 GetModuleFileNameW@12 GetModuleFileNameA@12 SetFileApisToOEM@0 GetStdHandle@4 GetTickCount@0 SetEvent@4 ResetEvent@4 LocalFree@4'.split()
    if not tool:names=[n.split('@')[0] for n in names]
    defs.write_text('LIBRARY KERNEL32.dll\nEXPORTS\n'+'\n'.join(names)+'\n')
    run('llvm-dlltool','--kill-at','-m','i386' if tool else 'i386:x86-64','-d',defs,'-l',lib)
    run('clang','--target='+('i686' if tool else 'x86_64')+'-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-Werror','-O2','-c',source/'probe.c','-o',obj)
    target='--target='+('i686' if tool else 'x86_64')+'-pc-windows-msvc'
    flags=[target,'-ffreestanding','-fno-builtin','-fno-stack-protector','-O1']
    for n,switches in [('runner.c',[]),('type.cpp',['-fno-rtti','-fno-exceptions','-fno-sized-deallocation']),('test.cpp',['-fms-compatibility-version=19.30','-fexceptions','-fcxx-exceptions'])]:
        run('clang',*flags,*switches,'-c',source/n,'-o',tmp/(n+'.obj'))
        if n=='test.cpp':run('clang',*flags,*switches,'-S',n,'-o',w/'compiler.s',cwd=source)
    original=w.name.startswith('leg')
    (tmp/'crt.def').write_text('LIBRARY msvcrt.dll\nEXPORTS\n'+('__CxxFrameHandler' if original else '__CxxFrameHandler3')+'\n_CxxThrowException'+('@8' if tool else '')+'\n')
    run('llvm-dlltool','--kill-at','-m','i386' if tool else 'i386:x86-64','-d',tmp/'crt.def','-l',tmp/'crt.lib')
    run('lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0',*(['/fixed','/base:0x400000'] if tool else ['/fixed','/base:0x140000000']),'/out:'+str(exe),obj,lib,*[tmp/(n+'.obj') for n in ('runner.c','type.cpp','test.cpp')],tmp/'crt.lib',*(['/alternatename:___CxxFrameHandler3=___CxxFrameHandler' if tool else '/alternatename:__CxxFrameHandler3=__CxxFrameHandler'] if original else []))
def package(tmp,name,seed,seven):
    tool=w.name.endswith('32')
    executables=['cxxprobe.exe']
    build(tmp,tmp/executables[0],seed)
    info=subprocess.check_output(['llvm-readobj','--coff-imports','--file-headers',tmp/executables[0]],cwd=tmp,text=True)
    assert 'KERNEL32.dll' in info and 'Symbol: GetProcAddress' in info and 'Symbol: LoadLibraryA' in info and 'msvcrt.dll' in info.lower() and 'Symbol: _CxxThrowException' in info and 'Symbol: __CxxFrameHandler' in info and ('Symbol: __CxxFrameHandler3' in info)==(not w.name.startswith('leg'))
    (w/'headers.log').write_text(info.replace(str(tmp),'TMP'))
    product=m.gen_uuid()
    dst=w/'inputs'
    dst.mkdir(parents=True,exist_ok=True)
    package=dst/(name+'.msi')
    title='CxxProbe'
    db=m.init_database(str(package),schema,title,product,'1.2.3','Local QA')
    info=db.GetSummaryInformation(2)
    info.SetProperty(m.PID_CODEPAGE,1252)
    arch='Intel;1033' if tool else 'x64;1033'
    info.SetProperty(m.PID_TEMPLATE,arch)
    info.Persist()
    del info
    def data(table,*rows):m.add_data(db,table,list(rows))
    folder='ProgramFilesFolder' if tool else 'ProgramFiles64Folder'
    data('Directory',('TARGETDIR',None,'SourceDir'),(folder,'TARGETDIR','.'),('APPROOT',folder,title))
    data('Component',('Main',m.gen_uuid(),'APPROOT',0 if tool else 256,None,'Payload0'))
    data('Feature',('Main',None,'Main',None,1,1,'APPROOT',0))
    data('FeatureComponents',('Main','Main'))
    seq=[('CostInitialize',None,800),('FileCost',None,900),('CostFinalize',None,1000),('InstallValidate',None,1400),('InstallInitialize',None,1500),('ProcessComponents',None,1600),('RemoveFiles',None,3500),('InstallFiles',None,4000),('RegisterProduct',None,6100),('PublishFeatures',None,6300),('PublishProduct',None,6400),('InstallFinalize',None,6600)]
    data('InstallExecuteSequence',*seq)
    cab=m.CAB('PayloadCab')
    for index,f in enumerate(executables):
        exe=tmp/f

        key='Payload'+str(index)
        data('File',(key,'Main',f,exe.stat().st_size,None,None,0,index+1))
        cab.append(str(exe),f,key)
    cab.commit(db)
    del db
    dest=tmp/name
    run(seven,'x','-y',package,'-o'+str(dest),stdout=subprocess.DEVNULL)
    run(seven,'x','-y',dest/'PayloadCab','-o'+str(dest/'extracted'),stdout=subprocess.DEVNULL)
    for i,f in enumerate(executables):
        source=(tmp/f).read_bytes()
        assert (dest/'extracted'/('Payload'+str(i))).read_bytes()==source

    db=m.OpenDatabase(str(package),m.MSIDBOPEN_READONLY)
    assert db.GetSummaryInformation(0).GetProperty(m.PID_TEMPLATE).decode()==arch
    return dict(product=product,arch=arch,files={f:sha((tmp/f).read_bytes()) for f in executables},sha256=sha(package.read_bytes()))

if __name__=='__main__':
    if not __debug__ or not m.AMD64:raise RuntimeError('Python 3.12 AMD64')
    w.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory() as d:
        case=package(Path(d),'cxxprobe',0,'C:/Program Files/7-Zip/7z.exe')
    block=(source/"challenge.bin").read_bytes()
    (w/'inputs'/'challenge.bin').write_bytes(block)
    (w/'fixtures.json').write_text(json.dumps(dict(cxxprobe=case,challenge=sha(block)),indent=2)+'\n')
