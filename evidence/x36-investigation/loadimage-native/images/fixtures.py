from pathlib import Path
import tempfile,subprocess,secrets,hashlib,json,sys,zipfile
import msilib as m
from msilib import schema
source=Path(__file__).resolve().parent
w=source/sys.argv[1]
assert w.name in ('lim32','lim64')
def run(*a,**kw):return subprocess.run(list(map(str,a)),check=True,**kw)
def sha(b):return hashlib.sha256(b).hexdigest()
def build(tmp,exe,seed):
    defs=tmp/'imports.def'
    lib=tmp/'imports.lib'
    obj=tmp/'peer.obj'
    tool=w.name=='lim32'
    names='ExitProcess@4 GetCurrentProcessId@0 WriteFile@20 ReadFile@20 CreateFileW@28 CloseHandle@4 GetLastError@0 SetLastError@4 GetCurrentThreadId@0 LoadLibraryA@4 GetProcAddress@8 FreeLibrary@4 CreateThread@24 GetExitCodeThread@8 WaitForSingleObject@8 CreateFileA@28 AreFileApisANSI@0 GetACP@0 GetOEMCP@0 GetModuleFileNameW@12 GetModuleFileNameA@12 SetFileApisToOEM@0 GetStdHandle@4 GetTickCount@0 SetEvent@4 ResetEvent@4 Sleep@4'.split()
    if not tool:names=[n.split('@')[0] for n in names]
    defs.write_text('LIBRARY KERNEL32.dll\nEXPORTS\n'+'\n'.join(names)+'\n')
    run('llvm-dlltool','--kill-at','-m','i386' if tool else 'i386:x86-64','-d',defs,'-l',lib)
    ordlib=tmp/'controls.lib'
    ctl=tmp/'controls.def'
    ctl.write_text('LIBRARY COMCTL32.dll\nEXPORTS\n'+('InitCommonControls@0' if tool else 'InitCommonControls')+' @17 NONAME\n')
    run('llvm-dlltool','--kill-at','-m','i386' if tool else 'i386:x86-64','-d',ctl,'-l',ordlib)
    run('clang','--target='+('i686' if tool else 'x86_64')+'-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-Werror','-O2','-c',source/'probe.c','-o',obj)
    import struct
    pack=struct.pack
    challenge=(source/'challenge.bin').read_bytes()
    def dib(icon):
        xor=bytearray()
        mask=bytearray()
        for row in range(16):
            y=15-row
            m=0
            for x in range(16):
                transparent=(3*x+y+icon)%5==0
                t=challenge[(7*x+11*y+43*icon)%128]
                pixel=(34+8*x+64*icon,27+7*y,25+t%179)
                if transparent:
                    m|=1<<(31-x)
                    pixel=(0,0,0) if icon else (211,27,41)
                xor.extend(bytes((*pixel[::-1],0)))
            mask.extend(pack('>I',m))
        bits=xor+(mask if icon else b'')
        return pack('<IiiHHIIiiII',40,16,16*(1+icon),1,32,0,len(bits),0,0,0,0)+bits
    bm=dib(0);ico=dib(1)
    (tmp/'tile.bmp').write_bytes(pack('<2sIHHI',b'BM',14+len(bm),0,0,54)+bm)
    (tmp/'badge.ico').write_bytes(pack('<HHHBBBBHHII',0,1,1,16,16,0,0,1,32,len(ico),22)+ico)
    (tmp/'challenge.rc').write_text('172 BITMAP "tile.bmp"\n349 ICON "badge.ico"\n')
    res=tmp/'challenge.res'
    run('llvm-rc','/fo',res,'challenge.rc',cwd=tmp)
    run('lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0',*(['/fixed','/base:0x400000'] if tool else ['/fixed','/base:0x140000000']),'/out:'+str(exe),obj,lib,ordlib,res)


def package(tmp,name,seed,seven):
    tool=w.name=='lim32'
    executables=['limqa.exe']
    build(tmp,tmp/executables[0],seed)
    info=subprocess.check_output(['llvm-readobj','--coff-imports','--coff-exports','--coff-resources','--file-headers',tmp/executables[0]],cwd=tmp,text=True)
    assert 'KERNEL32.dll' in info and 'Symbol: GetProcAddress' in info and 'Symbol: LoadLibraryA' in info and 'msvcrt' not in info.lower() and 'Symbol: LocalFree' not in info
    (w/'headers.log').write_text(info.replace(str(tmp),'TMP'))
    import re
    assert re.search(r'Name: COMCTL32\.dll[^}]*Symbol:\s+\(17\)',info)
    product=m.gen_uuid()
    dst=w/'inputs'
    dst.mkdir(parents=True,exist_ok=True)
    package=dst/(name+'.msi')
    title='PosQA'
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
        case=package(Path(d),'limqa',0,'C:/Program Files/7-Zip/7z.exe')
    block=(source/"challenge.bin").read_bytes()
    (w/'inputs'/'challenge.bin').write_bytes(block)
    (w/'fixtures.json').write_text(json.dumps(dict(limqa=case,challenge=sha(block)),indent=2)+'\n')
