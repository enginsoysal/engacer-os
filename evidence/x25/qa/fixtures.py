from pathlib import Path
import tempfile,subprocess,secrets,hashlib,json,sys
import msilib as m
from msilib import schema
w=Path(__file__).resolve().parent
def run(*a,**kw):return subprocess.run(list(map(str,a)),check=True,**kw)
def sha(b):return hashlib.sha256(b).hexdigest()
def build(tmp,exe,kind,seed):
    obj=tmp/'probe.obj'
    if kind>=2:
        target='x86_64' if kind==4 else 'i686'
        run('clang','--target='+target+'-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-Werror','-O2','-DKIND='+str(kind),'-c',w/'library.c','-o',obj)
        run('lld-link','/dll','/entry:DllMain','/subsystem:console','/nodefaultlib','/timestamp:0','/dynamicbase','/fixed:no','/out:'+str(exe),obj,*([tmp/'wheel.lib'] if kind==3 else [tmp/'imports.lib'] if kind==5 else []))
        return
    lib=tmp/'imports.lib'
    src=w/('child.c' if kind else 'parent.c')
    exports=('ExitProcess@4 GetCurrentProcessId@0 GetCommandLineW@0 GetStdHandle@4 WriteFile@20 LoadLibraryW@4 GetProcAddress@8 FreeLibrary@4 GetLastError@0 SetLastError@4' if kind else 'CreateProcessW WaitForSingleObject GetExitCodeProcess ExitProcess GetStdHandle WriteFile CloseHandle GetCurrentProcessId GetLastError GetModuleFileNameW')
    defs=tmp/'imports.def'
    defs.write_text('LIBRARY KERNEL32.dll\nEXPORTS\n'+'\n'.join(exports.split())+'\n')
    run('llvm-dlltool','--kill-at','-m','i386' if kind else 'i386:x86-64','-d',defs,'-l',lib)
    target='i686' if kind else 'x86_64'
    run('clang','--target='+target+'-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-Werror','-O2','-DKIND='+str(kind),'-DSEED='+hex(seed),'-c',src,'-o',obj)
    run('lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0','/dynamicbase','/fixed:no','/out:'+str(exe),obj,lib)
def package(tmp,name,seed,seven):
    executables=['parent.exe','worker.exe','wheel.dll','orbit.dll','wide.dll','reject.dll']
    product=m.gen_uuid()
    dst=w/'inputs'/name
    dst.mkdir(parents=True,exist_ok=True)
    package=dst/'orbit.msi'
    db=m.init_database(str(package),schema,'Orbit',product,'1.2.3','Local QA')
    info=db.GetSummaryInformation(1)
    info.SetProperty(m.PID_CODEPAGE,1252)
    info.Persist()
    del info
    def data(table,*rows):m.add_data(db,table,list(rows))
    data('Directory',('TARGETDIR',None,'SourceDir'),('ProgramFiles64Folder','TARGETDIR','.'),('APPROOT','ProgramFiles64Folder','Orbit'))
    data('Component',('Main',m.gen_uuid(),'APPROOT',256,None,'Payload0'))
    data('Feature',('Main',None,'Main',None,1,1,'APPROOT',0))
    data('FeatureComponents',('Main','Main'))
    seq=[('CostInitialize',None,800),('FileCost',None,900),('CostFinalize',None,1000),('InstallValidate',None,1400),('InstallInitialize',None,1500),('ProcessComponents',None,1600),('RemoveFiles',None,3500),('InstallFiles',None,4000),('RegisterProduct',None,6100),('PublishFeatures',None,6300),('PublishProduct',None,6400),('InstallFinalize',None,6600)]
    data('InstallExecuteSequence',*seq)
    cab=m.CAB('PayloadCab')
    for index,f in enumerate(executables):
        exe=tmp/f
        build(tmp,exe,index,seed)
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
        (dst/(f+'.bin')).write_bytes(source)
    return dict(product=product,seed=seed,files={f:sha((tmp/f).read_bytes()) for f in executables},sha256=sha(package.read_bytes()))
if __name__=='__main__':
    if not __debug__ or not m.AMD64:raise RuntimeError('Python 3.12 AMD64')
    seven=sys.argv[1] if len(sys.argv)>1 else 'C:/Program Files/7-Zip/7z.exe'
    with tempfile.TemporaryDirectory() as d:
        result={k:package(Path(d),k,2*(secrets.randbits(30)+2),seven) for k in ['a','b']}
        (w/'fixtures.json').write_text(json.dumps(result,indent=2)+'\n')






