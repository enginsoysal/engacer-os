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
        exe.write_bytes(random.Random(str(salt)+filename).randbytes(16384))
        return exe
    obj=tmp/'probe.obj'
    defs=tmp/'kernel.def'
    lib=tmp/'kernel.lib'
    exports='ExitProcess GetCurrentProcessId GetModuleFileNameW CreateFileW CloseHandle ReadFile WriteFile'
    defs.write_text('LIBRARY KERNEL32.dll\nEXPORTS\n'+'\n'.join(exports.split())+'\n')
    run('llvm-dlltool','-m','i386:x86-64','-d',defs,'-l',lib)
    run('clang','--target=x86_64-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-Werror','-O2','-c',w/'probe.c','-o',obj)
    run('lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0','/dynamicbase','/fixed:no','/out:'+str(exe),obj,lib)
    return exe
def package(tmp,key,product,component,salt):
    version=1
    filenames=['measure.exe']+['part%02d.bin'%i for i in range(20)]
    files=[build(tmp,f,salt) for f in filenames]
    dst=w/'inputs'
    dst.mkdir(parents=True,exist_ok=True)
    package=dst/(key+'.msi')
    title='Meter'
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
    seq=[('CostInitialize',None,800),('FileCost',None,900),('CostFinalize',None,1000),('InstallValidate',None,1400),('InstallInitialize',None,1500),('ProcessComponents',None,1600),('RemoveFiles',None,3500),('InstallFiles',None,4000),('RegisterProduct',None,6100),('PublishFeatures',None,6300),('PublishProduct',None,6400),('InstallFinalize',None,6600)]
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
    return dict(product=product,component=component,version=version,salt=salt,files={f.name:sha(f.read_bytes()) for f in files},sha256=sha(package.read_bytes()),cabinet=healthy)
if __name__=='__main__':
    if not __debug__ or not m.AMD64:raise RuntimeError('Python 3.12 AMD64')
    with tempfile.TemporaryDirectory() as d:
        result=package(Path(d),'meter',m.gen_uuid(),m.gen_uuid(),secrets.randbits(32))
    (w/'fixtures.json').write_text(json.dumps(result,indent=2)+'\n')
    (w/'seed.bin').write_bytes(secrets.token_bytes(4))
