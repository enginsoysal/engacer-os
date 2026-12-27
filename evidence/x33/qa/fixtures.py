from pathlib import Path
import tempfile,subprocess,secrets,hashlib,json,random,struct
import msilib as m
from msilib import schema
w=Path(__file__).resolve().parent
def run(*a,**kw):return subprocess.run(list(map(str,a)),check=True,**kw)
def sha(b):return hashlib.sha256(b).hexdigest()
def build(tmp,filename,salt,version):
    exe=tmp/filename
    if filename=='tail.dat':
        exe.write_bytes(random.Random(salt).randbytes(2*1024*1024 if version==3 else 65536))
        return exe
    obj=tmp/'probe.obj'
    options=['-DSALT='+hex(salt)+'u','-DVERSION='+str(version)+'u']
    if filename=='sample.dll':
        options.append('-DLIBRARY')
        link=['/entry:DllMain','/dll']
    else:
        options.append('-D'+{'measure.exe':'APP','stop.exe':'SERVICE_STOP','worker.exe':'SERVICE_WORKER','start.exe':'START'}[filename])
        link=['/entry:entry']
        for library,names in [('KERNEL32','ExitProcess GetLastError GetModuleFileNameW Sleep CreateEventW SetEvent CloseHandle WaitForSingleObject GetCurrentProcessId CreateFileW WriteFile ReadFile LoadLibraryW FreeLibrary GetProcAddress'),
                              ('ADVAPI32','StartServiceCtrlDispatcherW RegisterServiceCtrlHandlerW SetServiceStatus OpenSCManagerW OpenServiceW CreateServiceW CloseServiceHandle StartServiceW ControlService QueryServiceStatus')]:
            defs=tmp/(library+'.def')
            lib=tmp/(library+'.lib')
            defs.write_text('LIBRARY '+library+'.dll\nEXPORTS\n'+'\n'.join(names.split())+'\n')
            run('llvm-dlltool','-m','i386:x86-64','-d',defs,'-l',lib)
            link.append(lib)
    run('clang','--target=x86_64-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-O2',*options,'-c',w/'probe.c','-o',obj)
    run('lld-link','/subsystem:console','/nodefaultlib','/timestamp:0','/dynamicbase','/fixed:no','/out:'+str(exe),obj,*link)
    return exe
def final_block(cab):
    assert cab[:4]==b'MSCF' and struct.unpack_from('<H',cab,26)[0]==1
    pos,count=struct.unpack_from('<IH',cab,36)
    assert count>8
    for _ in range(count):
        check,size,_=struct.unpack_from('<IHH',cab,pos)
        offset=pos
        pos+=8+size
    assert pos==len(cab) and check>1
    return offset
def package(tmp,key,product,component,salt):
    version=1 if key=='b' else int(key[1])
    filenames=['worker.exe','start.exe','stop.exe'] if key=='b' else ['measure.exe','sample.dll','tail.dat']
    files=[build(tmp,f,salt,version) for f in filenames]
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
    defect=None
    if key=='a3':
        b=bytearray(cab.read_bytes())
        off=final_block(b)
        assert b[off+8:off+10]==b'CK'
        # Invalid DEFLATE block type. Keep CAB checksum consistent by updating
        # the same byte of the XOR over the first packed 32-bit word.
        delta=(b[off+10]&6)^6
        assert delta and b[off+10]&6!=6
        defect=dict(offset=off,delta=delta)
        b[off+10]^=delta
        b[off+2]^=delta
        cab.write_bytes(b)
    data('Media',(1,3,None,'#PayloadCab',None,None))
    m.add_stream(db,'PayloadCab',str(cab))
    db.Commit()
    del db
    return dict(product=product,component=component,version=version,salt=salt,files={f.name:sha(f.read_bytes()) for f in files},sha256=sha(package.read_bytes()),cabinet=healthy,defect=defect)
if __name__=='__main__':
    if not __debug__ or not m.AMD64:raise RuntimeError('Python 3.12 AMD64')
    result={}
    a=m.gen_uuid();component=m.gen_uuid()
    for name in ('a1','b','a2','a3'):
        with tempfile.TemporaryDirectory() as d:
            result[name]=package(Path(d),name,a if name!='b' else m.gen_uuid(),component if name!='b' else m.gen_uuid(),secrets.randbits(32))
    (w/'fixtures.json').write_text(json.dumps(result,indent=2)+'\n')
    (w/'seed.bin').write_bytes(secrets.token_bytes(32))

