from pathlib import Path
import tempfile,subprocess,secrets,hashlib,json
import msilib as m
from msilib import schema
w=Path(__file__).resolve().parent
def run(*a,**kw):return subprocess.run(list(map(str,a)),check=True,**kw)
def sha(b):return hashlib.sha256(b).hexdigest()
def build(tmp,bits,kind,config):
    import struct
    defs=tmp/'imports.def'
    lib=tmp/'imports.lib'
    obj=tmp/'fixture.obj'
    exe=tmp/(('parent' if kind=='parent' else 'child ')+str(bits)+'.exe')
    exports='ExitProcess@4 GetCurrentProcessId@0 GetCurrentDirectoryW@8 CreateFileW@28 WriteFile@20 CloseHandle@4 '
    exports+=('CreateProcessW@40 WaitForSingleObject@8 GetExitCodeProcess@8 GetLastError@0 GetStdHandle@4'
              if kind=='parent' else 'GetCommandLineW@0 ReadFile@20')
    defs.write_text('LIBRARY KERNEL32.dll\nEXPORTS\n'+'\n'.join(e if bits==32 else e.split('@')[0] for e in exports.split())+'\n')
    run('llvm-dlltool','--kill-at','-m','i386' if bits==32 else 'i386:x86-64','-d',defs,'-l',lib)
    target='i686' if bits==32 else 'x86_64'
    if kind=='parent':
        (tmp/'parameters.h').write_text(''.join(f'static W {k}[]=L{json.dumps(config[k])};\n' for k in ('cmd','missing','cwd','report')))
    run('clang','--target='+target+'-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-Werror','-O2','-D'+kind.upper(),'-I',tmp,'-c',w/'probe.c','-o',obj)
    run('lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0','/dynamicbase','/fixed:no','/out:'+str(exe),obj,lib)
    b=exe.read_bytes()
    offset=struct.unpack_from('<I',b,60)[0]
    assert b[offset:offset+4]==b'PE\0\0'
    machine=struct.unpack_from('<H',b,offset+4)[0]
    assert machine==(0x14c if bits==32 else 0x8664)
    return exe.name
def package(tmp,executables,seven):
    name='mixed'
    product=m.gen_uuid()
    dst=w/'inputs'
    dst.mkdir(parents=True,exist_ok=True)
    package=dst/(name+'.msi')
    title='Mixed'
    db=m.init_database(str(package),schema,title,product,'1.2.3','Local QA')
    info=db.GetSummaryInformation(2)
    info.SetProperty(m.PID_CODEPAGE,1252)
    arch='x64;1033'
    info.SetProperty(m.PID_TEMPLATE,arch)
    info.Persist()
    del info
    def data(table,*rows):m.add_data(db,table,list(rows))
    folder='ProgramFiles64Folder'
    data('Directory',('TARGETDIR',None,'SourceDir'),(folder,'TARGETDIR','.'),('APPROOT',folder,title))
    data('Component',('Main',m.gen_uuid(),'APPROOT',256,None,'Payload0'))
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
    seven='C:/Program Files/7-Zip/7z.exe'
    with tempfile.TemporaryDirectory() as d:
        tmp=Path(d)
        cases={}
        exes=[]
        for bits in (32,64):
            tag=secrets.token_hex(5)
            case=dict(cmd=f'"child {96-bits}.exe" "two words {tag}" "" end',
                      missing=f'"absent {tag}.exe" "two words"',
                      cwd='C:\\Users\\Owner\\Documents\\Run '+tag,report=f'parent{bits}.bin')
            for kind in ('parent','child'):exes.append(build(tmp,bits,kind,case))
            case['challenge']=(bytes([(20 if bits==32 else 100)+secrets.randbelow(60)])+secrets.token_bytes(15)).hex()
            cases[str(bits)]=case
        result=package(tmp,exes,seven)
        result['cases']=cases
        (w/'fixtures.json').write_text(json.dumps(result,indent=2)+'\n')
