from pathlib import Path
import tempfile,subprocess,secrets,hashlib,json,sys,zipfile
import msilib as m
from msilib import schema
w=Path(__file__).resolve().parent
def run(*a,**kw):return subprocess.run(list(map(str,a)),check=True,**kw)
def sha(b):return hashlib.sha256(b).hexdigest()
def build(tmp,exe,seed):
    defs=tmp/'imports.def'
    lib=tmp/'imports.lib'
    obj=tmp/'peer.obj'
    defs.write_text('LIBRARY KERNEL32.dll\nEXPORTS\nExitProcess\nGetStdHandle\nWriteFile\n')
    run('llvm-dlltool','-m','i386:x86-64','-d',defs,'-l',lib)
    run('clang','--target=x86_64-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-Werror','-O2','-DSEED='+hex(seed),'-c',w/'peer.c','-o',obj)
    run('lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0','/dynamicbase','/fixed:no','/out:'+str(exe),obj,lib)
def package(tmp,name,seed,seven):
    tool=name=='tool'
    executables=['FASM.EXE','LICENSE.TXT'] if tool else ['peer.exe']
    product=m.gen_uuid()
    dst=w/'inputs'
    dst.mkdir(parents=True,exist_ok=True)
    package=dst/(name+'.msi')
    title='Assembler' if tool else 'Control'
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
    seven='C:/Program Files/7-Zip/7z.exe'
    archive=Path(sys.argv[1]) if len(sys.argv)>1 else w.parent/'x26'/'fasmw17335.zip'
    digest=sha(archive.read_bytes())
    assert digest=='8ef871b369638f63d2df475a64e9f574da06b601db5a3fcb8c12654b7bcf5e81'
    with tempfile.TemporaryDirectory() as d:
        tmp=Path(d)
        seed=secrets.randbits(32)
        build(tmp,tmp/'peer.exe',seed)
        with zipfile.ZipFile(archive) as z:
            for f in ('FASM.EXE','LICENSE.TXT'):(tmp/f).write_bytes(z.read(f))
        result={k:package(tmp,k,seed,seven) for k in ['tool','peer']}
        result.update(source='https://flatassembler.net/fasmw17335.zip',archive=digest,seed=hex(seed),inputs={})
        for name in ('alpha','beta','broken'):
            n=secrets.randbelow(30000)+16
            source='format binary\r\n'+('db (1 +\r\n' if name=='broken' else f'db {n} mod 241\r\ndw {n} * 2 + 3\r\ndd {n} * {n} - 4\r\n')
            result['inputs'][name]=dict(n=n,source=source)
            (w/'inputs'/(name+'.asm')).write_bytes(source.encode())
        assert result['inputs']['alpha']['n']!=result['inputs']['beta']['n']
        (w/'fixtures.json').write_text(json.dumps(result,indent=2)+'\n')
