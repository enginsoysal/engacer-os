from pathlib import Path
import tempfile,hashlib,subprocess,sys,json,pefile,msilib as m,secrets
from msilib import schema
if not __debug__:raise RuntimeError('No -O')
w=Path(__file__).resolve().parent
def sha(x):return hashlib.sha256(x).hexdigest()
def run(*a):subprocess.run(list(map(str,a)),check=True,stdout=subprocess.DEVNULL)
def build(tmp,kind,code):
    obj=tmp/'probe.obj'
    lib=tmp/'imports.lib'
    defs=tmp/'imports.def'
    exe=tmp/'check.exe'
    defs.write_text('LIBRARY KERNEL32.dll\nEXPORTS\nLoadLibraryA@4\nGetProcAddress@8\nExitProcess@4\nFreeLibrary@4\nGetLastError@0\n')
    run('llvm-dlltool','--kill-at','-m','i386','-d',defs,'-l',lib)
    flag='-DRESULT='+str(code)
    run('clang','--target=i686-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-Werror','-O1','-mno-sse','-mno-sse2',flag,'-c',w/'module.c','-o',obj)
    run('lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0','/dynamicbase','/fixed:no','/out:'+str(exe),obj,lib)
    assert b'xmm' not in subprocess.check_output(['llvm-objdump','-d',str(exe)])
    blob=exe.read_bytes()
    pe=pefile.PE(data=blob)
    names=[i.name.decode() for i in pe.DIRECTORY_ENTRY_IMPORT[0].imports]
    assert len(pe.DIRECTORY_ENTRY_IMPORT)==1 and pe.DIRECTORY_ENTRY_IMPORT[0].dll.lower()==b'kernel32.dll'
    assert sorted(names)==['ExitProcess','FreeLibrary','GetLastError','GetProcAddress','LoadLibraryA'] and pe.FILE_HEADER.Machine==332
    return exe,dict(binary=sha(blob),seed=code,length=len(blob),image=pe.OPTIONAL_HEADER.SizeOfImage,entry=pe.OPTIONAL_HEADER.AddressOfEntryPoint,imports=names)
def package(tmp,kind,code):
    exe,data=build(tmp,kind,code)
    path=w/'inputs'/(kind+'.msi')
    db=m.init_database(str(path),schema,'Module lifetime observation',m.gen_uuid(),'1.0.0','Local QA')
    meta=db.GetSummaryInformation(2)
    meta.SetProperty(m.PID_CODEPAGE,1252)
    meta.SetProperty(m.PID_TEMPLATE,'Intel;1033')
    meta.Persist()
    del meta
    m.add_data(db,'Binary',[('ModuleFixture',m.Binary(str(exe)))])
    m.add_data(db,'CustomAction',[('Observe',3074,'ModuleFixture','')])
    m.add_data(db,'InstallExecuteSequence',[('InstallInitialize',None,1500),('Observe',None,1750),('InstallFinalize',None,6600)])
    db.Commit()
    del db
    run('C:/Program Files/7-Zip/7z.exe','x','-y',path,'Binary.ModuleFixture','-o'+str(tmp))
    assert (tmp/'Binary.ModuleFixture').read_bytes()==exe.read_bytes()
    data.update(msi=sha(path.read_bytes()),bytes=path.stat().st_size)
    return data
if __name__=='__main__':
    cases={}
    if 'rebuild' in sys.argv:
        info=json.loads((w/'module.json').read_bytes())
        for k,r in info.items():
            with tempfile.TemporaryDirectory() as d:
                _,meta=build(Path(d),k,r['seed'])
                assert all(r[key]==v for key,v in meta.items())
                print(k,meta)
    else:
        for k in ('module',):
            with tempfile.TemporaryDirectory() as d:
                cases[k]=package(Path(d),k,secrets.randbelow(32)+20)
        (w/'module.json').write_text(json.dumps(cases,indent=2)+'\n')
        print(cases)


