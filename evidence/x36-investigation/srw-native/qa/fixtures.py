from pathlib import Path
import tempfile,subprocess,secrets,hashlib,json,sys,zipfile
import msilib as m
from msilib import schema
source=Path(__file__).resolve().parent
w=source/sys.argv[1]
assert w.name in ('vri32','vri64')
def run(*a,**kw):return subprocess.run(list(map(str,a)),check=True,**kw)
def sha(b):return hashlib.sha256(b).hexdigest()
names36=['vriqa.exe']
def build(tmp,exe,seed):
    defs=tmp/'imports.def'
    lib=tmp/'imports.lib'
    obj=tmp/'peer.obj'
    tool=w.name=='vri32'
    names='AcquireSRWLockExclusive ReleaseSRWLockShared TryAcquireSRWLockExclusive TryAcquireSRWLockShared SleepConditionVariableSRW CreateProcessW GetCommandLineW SetEnvironmentVariableW GetEnvironmentVariableW GetModuleHandleA QueryPerformanceCounter QueryPerformanceFrequency GetExitCodeProcess@8 ExitProcess@4 GetCurrentProcessId@0 WriteFile@20 ReadFile@20 CreateFileW@28 CloseHandle@4 GetLastError@0 SetLastError@4 GetCurrentThreadId@0 LoadLibraryA@4 GetProcAddress@8 FreeLibrary@4 CreateThread@24 GetExitCodeThread@8 WaitForSingleObject@8 CreateFileA@28 AreFileApisANSI@0 GetACP@0 GetOEMCP@0 GetModuleFileNameW@12 GetModuleFileNameA@12 SetFileApisToOEM@0 GetStdHandle@4 GetTickCount@0 SetEvent@4 ResetEvent@4 Sleep@4'.split()
    if not tool:names=[n.split('@')[0] for n in names]
    defs.write_text('LIBRARY KERNEL32.dll\nEXPORTS\n'+'\n'.join(names)+'\n')
    run('llvm-dlltool','--kill-at','-m','i386' if tool else 'i386:x86-64','-d',defs,'-l',lib)
    ordlib=tmp/'controls.lib'
    ctl=tmp/'controls.def'
    ctl.write_text('LIBRARY COMCTL32.dll\nEXPORTS\n'+('InitCommonControls@0' if tool else 'InitCommonControls')+' @17 NONAME\n')
    run('llvm-dlltool','--kill-at','-m','i386' if tool else 'i386:x86-64','-d',ctl,'-l',ordlib)
    run('clang','--target='+('i686' if tool else 'x86_64')+'-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-Werror','-O2','-c','-DMODE='+str(names36.index(exe.name)),source/'probe.c','-o',obj)

    extra=[]
    if exe.name!='plain.exe':
        bits=32 if tool else 64
        seed=(source/'challenge.bin').read_bytes()
        v=list(seed[bits:bits+4])
        version=','.join(map(str,v))
        rc=tmp/'version.rc'
        rc.write_text("""LANGUAGE 9, 1
1 VERSIONINFO
FILEVERSION """+version+"""
PRODUCTVERSION 7,8,9,"""+str(bits)+"""
FILEFLAGSMASK 0x3fL
FILEFLAGS 0
FILEOS 0x40004L
FILETYPE 1
FILESUBTYPE 0
BEGIN
 BLOCK "StringFileInfo"
 BEGIN
  BLOCK "040904b0"
  BEGIN
   VALUE "FileVersion", \""""+version.replace(',','.')+"""\\0"
   VALUE "ProductName", "Caf\u00e9 \u03a9 Kit """+str(bits)+"""\\0"
  END
 END
 BLOCK "VarFileInfo"
 BEGIN
  VALUE "Translation", 0x409, 1200
 END
END
""",encoding="utf-8")
        extra=[tmp/'version.res']
        run('llvm-rc','/c','65001','/fo',extra[0],rc)
    libs=[('ntdll', 'RtlInitializeSRWLock RtlAcquireSRWLockExclusive RtlAcquireSRWLockShared RtlTryAcquireSRWLockExclusive RtlTryAcquireSRWLockShared RtlReleaseSRWLockExclusive RtlReleaseSRWLockShared RtlInitializeConditionVariable RtlWakeConditionVariable RtlWakeAllConditionVariable RtlSleepConditionVariableSRW')]
    for i,(library,symbols) in enumerate(libs):
        f=tmp/f'ct{i}.def'
        f.write_text('LIBRARY '+library+'.dll\nEXPORTS\n'+'\n'.join(symbols.split())+'\n')
        libpath=f.with_suffix('.lib')
        run('llvm-dlltool','-m','i386:x86-64','-d',f,'-l',libpath)
        extra.append(libpath)
    runtime=tmp/'msvc.def'
    runtime.write_text('LIBRARY msvcrt.dll\nEXPORTS\n_errno\n')
    run('llvm-dlltool','-m','i386:x86-64','-d',runtime,'-l',tmp/'msvc.lib')
    extra.append(tmp/'msvc.lib')
    run('lld-link' ,'/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0',*(['/fixed','/base:0x400000'] if tool else ['/fixed','/base:0x140000000']),'/out:'+str(exe),obj,lib,ordlib,*extra)
    if exe.name=='bad.exe':
        b=bytearray(exe.read_bytes())
        i=b.index('VS_VERSION_INFO\0'.encode('utf-16le'))-6
        b[i:i+2]=b'\x02\x00'
        exe.write_bytes(b)



def package(tmp,name,seed,seven):
    tool=w.name=='vri32'
    executables=names36
    for name2 in executables:build(tmp,tmp/name2,seed)
    from reference import oracle
    record=oracle(tmp/'vriqa.exe')
    (w/'windows.json').write_text(json.dumps(record,indent=2))
    info=subprocess.check_output(['llvm-readobj','--coff-imports','--coff-exports','--file-headers',tmp/executables[0]],cwd=tmp,text=True)
    for n in names36:
        raw=subprocess.check_output(['llvm-readobj','--coff-imports','--coff-exports','--file-headers',tmp/n],cwd=tmp,text=True)
        (w/(n+'.txt')).write_text(raw.replace(str(tmp),'TMP'))
        assert 'ntdll.dll' in raw if n.endswith('.exe') else True
    assert all('Symbol: '+sym+' ' in info for sym in ['RtlInitializeSRWLock', 'RtlAcquireSRWLockExclusive', 'RtlAcquireSRWLockShared', 'RtlTryAcquireSRWLockExclusive', 'RtlTryAcquireSRWLockShared', 'RtlReleaseSRWLockExclusive', 'RtlReleaseSRWLockShared', 'RtlInitializeConditionVariable', 'RtlWakeConditionVariable', 'RtlWakeAllConditionVariable', 'RtlSleepConditionVariableSRW'])
    (w/'headers.log').write_text(info.replace(str(tmp),'TMP'))
    import re
    assert re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',info)
    product=m.gen_uuid()
    dst=w/'inputs'
    dst.mkdir(parents=True,exist_ok=True)
    package=dst/(name+'.msi')
    title='PosQA'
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
        case=package(Path(d),'vriqa',0,'C:/Program Files/7-Zip/7z.exe')
    block=(source/"challenge.bin").read_bytes()
    (w/'inputs'/'challenge.bin').write_bytes(block)
    (w/'fixtures.json').write_text(json.dumps(dict(vriqa=case,challenge=sha(block)),indent=2)+'\n')
