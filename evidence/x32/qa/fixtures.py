from pathlib import Path
import tempfile,subprocess,secrets,hashlib,json
import msilib as m
from msilib import schema
w=Path(__file__).resolve().parent
def run(*a,**kw):return subprocess.run(list(map(str,a)),check=True,**kw)
def sha(b):return hashlib.sha256(b).hexdigest()
def names(name):
    leaf='meter.dll' if name=='a' else 'remote.dll'
    return ['reader64.exe','reader32.exe','System/System32/sample.dll','System/SysWOW64/sample.dll','System/System32/'+leaf,'System/SysWOW64/'+leaf]
def build(tmp,name,index,salt):
    import struct
    rel=names(name)[index]
    exe=tmp/rel
    exe.parent.mkdir(parents=True,exist_ok=True)
    obj=tmp/'probe.obj'
    target='i686' if index%2 else 'x86_64'
    options=[]
    if index<2:
        defs=tmp/'imports.def'
        lib=tmp/'imports.lib'
        exports='ExitProcess@4 GetCurrentProcessId@0 CreateFileW@28 WriteFile@20 CloseHandle@4 GetLastError@0 GetStdHandle@4 ReadFile@20 LoadLibraryW@4 GetProcAddress@8 FreeLibrary@4 GetTempPathW@8 CreateEventW@16 WaitForSingleObject@8'
        defs.write_text('LIBRARY KERNEL32.dll\nEXPORTS\n'+'\n'.join(e if index%2 else e.split('@')[0] for e in exports.split())+'\n')
        run('llvm-dlltool','--kill-at','-m','i386' if index%2 else 'i386:x86-64','-d',defs,'-l',lib)
        adv=tmp/'adv.lib'
        exports='RegOpenKeyExW@20 RegCreateKeyExW@36 RegQueryValueExW@24 RegSetValueExW@24 RegCloseKey@4'
        defs.write_text('LIBRARY ADVAPI32.dll\nEXPORTS\n'+'\n'.join(e if index%2 else e.split('@')[0] for e in exports.split())+'\n')
        run('llvm-dlltool','--kill-at','-m','i386' if index%2 else 'i386:x86-64','-d',defs,'-l',adv)
        if name=='a':options=['-DMETER']
        link=['/entry:entry',lib,adv]
    else:
        options=['-DLIBRARY','-DSALT='+hex(salt)+'u']
        link=['/entry:DllMain','/dll']
    run('clang','--target='+target+'-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-Werror','-O2',*options,'-c',w/'probe.c','-o',obj)
    run('lld-link','/subsystem:console','/nodefaultlib','/timestamp:0','/dynamicbase','/fixed:no','/out:'+str(exe),obj,*link)
    b=exe.read_bytes()
    offset=struct.unpack_from('<I',b,60)[0]
    assert b[offset:offset+4]==b'PE\0\0'
    machine=struct.unpack_from('<H',b,offset+4)[0]
    assert machine==(0x14c if index%2 else 0x8664)
    assert bool(b[offset+23]&32)==(index>=2)
    assert len(b)<8192
    return rel
def package(tmp,name,salts,seven):
    executables=[build(tmp,name,i,salts[i-2] if i>=2 else 0) for i in range(6)]
    product=m.gen_uuid()
    dst=w/'inputs'
    dst.mkdir(parents=True,exist_ok=True)
    package=dst/(name+'.msi')
    title='Meter' if name=='a' else 'Remote'
    db=m.init_database(str(package),schema,title,product,'1.2.3','Local QA')
    info=db.GetSummaryInformation(2)
    info.SetProperty(m.PID_CODEPAGE,1252)
    arch='x64;1033'
    info.SetProperty(m.PID_TEMPLATE,arch)
    info.Persist()
    del info
    def data(table,*rows):m.add_data(db,table,list(rows))
    folder='ProgramFiles64Folder'
    data('Directory',('TARGETDIR',None,'SourceDir'),(folder,'TARGETDIR','.'),('APPROOT',folder,title),('VIEWS','APPROOT','System'),('VIEW64','VIEWS','System32'),('VIEW32','VIEWS','SysWOW64'))
    data('Component',('Main',m.gen_uuid(),'APPROOT',256,None,'Payload0'),('Sys64',m.gen_uuid(),'VIEW64',256,None,'Payload2'),('Sys32',m.gen_uuid(),'VIEW32',0,None,'Payload3'))
    data('Feature',('Main',None,'Main',None,1,1,'APPROOT',0))
    data('FeatureComponents',('Main','Main'),('Main','Sys64'),('Main','Sys32'))
    seq=[('CostInitialize',None,800),('FileCost',None,900),('CostFinalize',None,1000),('InstallValidate',None,1400),('InstallInitialize',None,1500),('ProcessComponents',None,1600),('RemoveFiles',None,3500),('InstallFiles',None,4000),('RegisterProduct',None,6100),('PublishFeatures',None,6300),('PublishProduct',None,6400),('InstallFinalize',None,6600)]
    data('InstallExecuteSequence',*seq)
    cab=m.CAB('PayloadCab')
    for index,f in enumerate(executables):
        exe=tmp/f

        key='Payload'+str(index)
        data('File',(key,['Main','Main','Sys64','Sys32','Sys64','Sys32'][index],exe.name,exe.stat().st_size,None,None,0,index+1))
        cab.append(str(exe),exe.name,key)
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
    return dict(salts=salts,product=product,arch=arch,files={f:sha((tmp/f).read_bytes()) for f in executables},sha256=sha(package.read_bytes()))
if __name__=='__main__':
    if not __debug__ or not m.AMD64:raise RuntimeError('Python 3.12 AMD64')
    seven='C:/Program Files/7-Zip/7z.exe'
    result={}
    for name in ('a','b'):
        with tempfile.TemporaryDirectory() as d:
            result[name]=package(Path(d),name,[secrets.randbits(32) for i in range(4)],seven)
    (w/'fixtures.json').write_text(json.dumps(result,indent=2)+'\n')
    (w/'seed.bin').write_bytes(secrets.token_bytes(16))
