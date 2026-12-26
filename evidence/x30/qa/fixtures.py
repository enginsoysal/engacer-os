from pathlib import Path
import tempfile,subprocess,secrets,hashlib,json
import msilib as m
from msilib import schema
w=Path(__file__).resolve().parent
def run(*a,**kw):return subprocess.run(list(map(str,a)),check=True,**kw)
def sha(b):return hashlib.sha256(b).hexdigest()
def build(tmp,name,index):
    import struct
    rel='reader32.exe' if index else 'reader64.exe'
    exe=tmp/rel
    obj=tmp/'probe.obj'
    target='i686' if index else 'x86_64'
    options=['-DMETER'] if name=='a' else []
    link=[]
    for library,exports in [('KERNEL32','ExitProcess@4 GetCurrentProcessId@0 CreateFileW@28 WriteFile@20 CloseHandle@4 GetStdHandle@4'),
                            ('ADVAPI32','RegOpenKeyExW@20 RegQueryValueExW@24 RegCreateKeyExW@36 RegSetValueExW@24 RegCloseKey@4')]:
        defs=tmp/(library+'.def')
        lib=tmp/(library+'.lib')
        defs.write_text('LIBRARY '+library+'.dll\nEXPORTS\n'+'\n'.join(e if index else e.split('@')[0] for e in exports.split())+'\n')
        run('llvm-dlltool','--kill-at','-m','i386' if index else 'i386:x86-64','-d',defs,'-l',lib)
        link.append(lib)
    run('clang','--target='+target+'-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-Werror','-O2',*options,'-c',w/'probe.c','-o',obj)
    run('lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0','/dynamicbase','/fixed:no','/out:'+str(exe),obj,*link)
    b=exe.read_bytes()
    offset=struct.unpack_from('<I',b,60)[0]
    assert b[offset:offset+4]==b'PE\0\0'
    machine=struct.unpack_from('<H',b,offset+4)[0]
    assert machine==(0x14c if index else 0x8664)
    return rel
def package(tmp,name,seven):
    executables=[build(tmp,name,i) for i in range(2)]
    values={bits:secrets.token_hex(16) for bits in ('32','64')}
    valueName='Target' if name=='a' else 'Control'
    key=r'Software\Field\Branch'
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
    data('Directory',('TARGETDIR',None,'SourceDir'),(folder,'TARGETDIR','.'),('APPROOT',folder,title))
    data('Component',('Wide',m.gen_uuid(),'APPROOT',256,None,'Payload0'),('Narrow',m.gen_uuid(),'APPROOT',0,None,'Payload1'))
    data('Feature',('Main',None,'Main',None,1,1,'APPROOT',0))
    data('FeatureComponents',('Main','Wide'),('Main','Narrow'))
    data('Registry',('View64',2,key,valueName,'#x'+values['64'],'Wide'),('View32',2,key,valueName,'#x'+values['32'],'Narrow'))
    seq=[('CostInitialize',None,800),('FileCost',None,900),('CostFinalize',None,1000),('InstallValidate',None,1400),('InstallInitialize',None,1500),('ProcessComponents',None,1600),('RemoveFiles',None,3500),('InstallFiles',None,4000),('WriteRegistryValues',None,5000),('RegisterProduct',None,6100),('PublishFeatures',None,6300),('PublishProduct',None,6400),('InstallFinalize',None,6600)]
    data('InstallExecuteSequence',*seq)
    cab=m.CAB('PayloadCab')
    for index,f in enumerate(executables):
        exe=tmp/f

        fid='Payload'+str(index)
        data('File',(fid,['Wide','Narrow'][index],exe.name,exe.stat().st_size,None,None,0,index+1))
        cab.append(str(exe),exe.name,fid)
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
    return dict(values=values,key=key,valueName=valueName,product=product,arch=arch,files={f:sha((tmp/f).read_bytes()) for f in executables},sha256=sha(package.read_bytes()))
if __name__=='__main__':
    if not __debug__ or not m.AMD64:raise RuntimeError('Python 3.12 AMD64')
    seven='C:/Program Files/7-Zip/7z.exe'
    result={}
    for name in ('a','b'):
        with tempfile.TemporaryDirectory() as d:
            result[name]=package(Path(d),name,seven)
    (w/'fixtures.json').write_text(json.dumps(result,indent=2)+'\n')

