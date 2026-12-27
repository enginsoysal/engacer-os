from pathlib import Path
import tempfile,subprocess,secrets,hashlib,json,sys,zipfile
import msilib as m
from msilib import schema
source=Path(__file__).resolve().parent
w=source/sys.argv[1]
assert w.name in ('crtcheck','crtdamaged')
def run(*a,**kw):return subprocess.run(list(map(str,a)),check=True,**kw)
def sha(b):return hashlib.sha256(b).hexdigest()
def build(tmp,exe,seed):
    defs=tmp/'imports.def'
    lib=tmp/'imports.lib'
    obj=tmp/'peer.obj'
    defs.write_text('LIBRARY KERNEL32.dll\nEXPORTS\nExitProcess@4\nGetCurrentProcessId@0\nGetStdHandle@4\nWriteFile@20\nReadFile@20\nCreateFileW@28\nCloseHandle@4\nVirtualAlloc@16\nVirtualFree@12\nVirtualProtect@16\nGetLastError@0\nSetLastError@4\nGetTickCount@0\n')
    run('llvm-dlltool','--kill-at','-m','i386','-d',defs,'-l',lib)
    crt=tmp/'msvcrt.def'
    crt.write_text('LIBRARY MSVCRT.dll\nEXPORTS\nmalloc\nfree\n')
    run('llvm-dlltool','-m','i386','-d',crt,'-l',tmp/'msvcrt.lib')
    run('clang','--target=i686-pc-windows-msvc','-c',source/'calls.S','-o',tmp/'calls.obj')
    run('clang','-mno-sse','-mno-sse2',*(['-DMISMATCH'] if w.name=='crtdamaged' else []),'--target=i686-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-Werror','-O2','-DSEED='+hex(seed),'-c',source/'probe.c','-o',obj)
    run('lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0','/fixed','/base:0x400000','/out:'+str(exe),obj,lib,tmp/'calls.obj',tmp/'msvcrt.lib')
def package(tmp,name,seed,seven):
    tool=True
    executables=['crtprobe.exe']
    build(tmp,tmp/executables[0],seed)
    info=subprocess.check_output(['llvm-readobj','--coff-imports','--file-headers',tmp/executables[0]],cwd=tmp,text=True)
    assert 'MSVCRT.dll' in info and 'Symbol: malloc' in info and 'Symbol: free' in info and 'ImageBase: 0x400000' in info
    (w/'headers.log').write_text(info.replace(str(tmp),'TMP'))
    product=m.gen_uuid()
    dst=w/'inputs'
    dst.mkdir(parents=True,exist_ok=True)
    package=dst/(name+'.msi')
    title='CrtProbe'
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
        case=package(Path(d),'crtprobe',0,'C:/Program Files/7-Zip/7z.exe')
    block=secrets.token_bytes(32)
    (w/'inputs'/'challenge.bin').write_bytes(block)
    (w/'fixtures.json').write_text(json.dumps(dict(crtprobe=case,challenge=sha(block)),indent=2)+'\n')
