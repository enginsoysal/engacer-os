from pathlib import Path
import tempfile,subprocess,secrets,hashlib,json,random,struct
import msilib as m
from msilib import schema
w=Path(__file__).resolve().parent
def run(*a,**kw):return subprocess.run(list(map(str,a)),check=True,**kw)
def sha(b):return hashlib.sha256(b).hexdigest()
def build(tmp,filename,salt):
    exe=tmp/filename
    if filename.endswith('.bin'):
        exe.write_bytes(bytes.fromhex(salt))
        return exe
    obj=tmp/'probe.obj'
    defs=tmp/'kernel.def'
    lib=tmp/'kernel.lib'
    exports='ExitProcess GetCurrentProcessId GetModuleFileNameW CreateFileW CloseHandle ReadFile WriteFile Sleep GetStdHandle GetLastError'
    defs.write_text('LIBRARY KERNEL32.dll\nEXPORTS\n'+'\n'.join(exports.split())+'\n')
    run('llvm-dlltool','-m','i386:x86-64','-d',defs,'-l',lib)
    adv=tmp/'adv.lib'
    defs.write_text('LIBRARY ADVAPI32.dll\nEXPORTS\nRegOpenKeyExW\nRegQueryValueExW\nRegCloseKey\n')
    run('llvm-dlltool','-m','i386:x86-64','-d',defs,'-l',adv)
    options=['-DHOLD'] if filename=='hold.exe' else []
    run('clang','--target=x86_64-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-Werror','-O2',*options,'-c',w/'probe.c','-o',obj)
    run('lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0','/dynamicbase','/fixed:no','/out:'+str(exe),obj,lib,adv)
    return exe
def package(tmp,key,product,component,salt):
    version=1
    filenames=['read.exe','hold.exe','data.bin']
    files=[build(tmp,f,salt) for f in filenames]
    dst=w/'inputs'
    dst.mkdir(parents=True,exist_ok=True)
    package=dst/(key+'.msi')
    title='Peer' if key=='b' else 'Meter'
    version=str(version)+'.0.0'
    db=m.init_database(str(package),schema,title,product,version,'Local QA')
    info=db.GetSummaryInformation(2)
    info.SetProperty(m.PID_CODEPAGE,1252)
    info.SetProperty(m.PID_TEMPLATE,'x64;1033')
    info.Persist()
    del info
    def data(table,*rows):m.add_data(db,table,list(rows))
    folder='ProgramFiles64Folder'
    data('Directory',('TARGETDIR',None,'SourceDir'),(folder,'TARGETDIR','.'),('APPROOT',folder,title))
    data('Component',('Main',component,'APPROOT',256,None,'Payload0'))
    data('Feature',('Main',None,'Main',None,1,1,'APPROOT',0))
    data('FeatureComponents',('Main','Main'))
    value=secrets.token_hex(4)
    data('Registry',('View64',2,r'Software\Field','Value','#x'+value,'Main'))
    seq=[('CostInitialize',None,800),('FileCost',None,900),('CostFinalize',None,1000),('InstallValidate',None,1400),('InstallInitialize',None,1500),('ProcessComponents',None,1600),('RemoveRegistryValues',None,2600),('RemoveFiles',None,3500),('InstallFiles',None,4000),('WriteRegistryValues',None,5000),('RegisterProduct',None,6100),('PublishFeatures',None,6300),('PublishProduct',None,6400),('InstallFinalize',None,6600)]
    data('InstallExecuteSequence',*seq)
    cab=tmp/'payload.cab'
    cabfiles=[]
    for i,f in enumerate(files):
        fid='Payload'+str(i)
        data('File',(fid,'Main',f.name,f.stat().st_size,None,None,0,i+1))
        cabfiles.append((str(f),fid))
    m.FCICreate(str(cab),cabfiles)
    healthy=sha(cab.read_bytes())
    data('Media',(1,len(files),None,'#PayloadCab',None,None))
    m.add_stream(db,'PayloadCab',str(cab))
    db.Commit()
    del db
    return dict(value=value,product=product,component=component,version=version,salt=salt,files={f.name:sha(f.read_bytes()) for f in files},sha256=sha(package.read_bytes()),cabinet=healthy)
if __name__=='__main__':
    if not __debug__ or not m.AMD64:raise RuntimeError('Python 3.12 AMD64')
    result={}
    a=m.gen_uuid();component=m.gen_uuid()
    for name in ('a1','b','a2'):
        with tempfile.TemporaryDirectory() as d:
            result[name]=package(Path(d),name,a if name!='b' else m.gen_uuid(),component if name!='b' else m.gen_uuid(),secrets.token_hex(8))
    (w/'fixtures.json').write_text(json.dumps(result,indent=2)+'\n')

