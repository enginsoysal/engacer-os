"""Build disposable MSI fixtures with Windows Installer, Python 3.12 and LLVM."""
from pathlib import Path
import msilib as m
from msilib import schema
import secrets,hashlib,subprocess,json,tempfile,sys
w=Path(__file__).resolve().parent
def sha(data):return hashlib.sha256(data).hexdigest()
def run(*args,**kw):return subprocess.run(list(map(str,args)),check=True,**kw)
def build(base,source,dest,names=None):
    lib=base/'kernel32.lib'
    if not lib.exists():
        names=names or 'ExitProcess GetCommandLineA GetStdHandle WriteFile Sleep'
        d=base/'imports.def'
        d.write_text('LIBRARY KERNEL32.dll\nEXPORTS\n'+'\n'.join(names.split())+'\n')
        run('llvm-dlltool','-m','i386:x86-64','-d',d,'-l',lib)
    obj=base/'object.obj'
    run('clang','--target=x86_64-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-Werror','-O2','-c',source,'-o',obj)
    run('lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0','/dynamicbase','/out:'+str(dest),obj,lib)
def msi(base,name,helper,app):
    op={'interrupt':'w','exit7':'7'}.get(name,'0')
    x=secrets.token_hex(12+secrets.randbelow(32))
    y=''.join(format((int(v,16)+3+5*i)%16,'x') for i,v in enumerate(reversed(x))).encode('ascii')
    if name=='deny':y=b'5/5'
    digest=sha(y)
    claim=digest if name!='mismatch' else sha(y+b'!')
    if op!='w' and name!='deny':
        p=subprocess.run([helper,op,x],capture_output=True,timeout=8)
        assert p.stdout==y and p.returncode==int(op)
    action='Compute'+secrets.token_hex(5)
    source='Stream'+secrets.token_hex(5)
    product=m.gen_uuid()
    code=3074 if name=='elevated' else 1026
    mfile=w/'inputs'/(name+'.msi')
    db=m.init_database(str(mfile),schema,'Signal Desk',product,'1.2.3','Local QA')
    info=db.GetSummaryInformation(1)
    info.SetProperty(m.PID_CODEPAGE,1252)
    info.Persist()
    del info
    def data(table,*rows):m.add_data(db,table,list(rows))
    data('Directory',('TARGETDIR',None,'SourceDir'),('ProgramFiles64Folder','TARGETDIR','.'),('APPROOT','ProgramFiles64Folder','SIGNAL~1|Signal Desk'))
    data('Component',('Main',m.gen_uuid(),'APPROOT',256,None,'Payload'))
    data('Feature',('Main',None,'Main',None,1,1,'APPROOT',0))
    data('FeatureComponents',('Main','Main'))
    data('File',('Payload','Main','signal.exe',app.stat().st_size,None,None,0,1))
    data('Property',('INPUT',x),('MODE',op),('ENGACER_STDOUT_SHA256',claim))
    seq=[('CostInitialize',None,800),('FileCost',None,900),('CostFinalize',None,1000),('InstallValidate',None,1400),('InstallInitialize',None,1500),('ProcessComponents',None,1600),('RemoveFiles',None,3500),('InstallFiles',None,4000),('RegisterProduct',None,6100),('PublishFeatures',None,6300),('PublishProduct',None,6400),('InstallFinalize',None,6600)]
    if name!='plain':
        data('Binary',(source,m.Binary(str(helper))))
        data('CustomAction',(action,code,source,'[MODE] [INPUT]'))
        seq.insert(8,(action,'NOT Installed',4201))
    data('InstallExecuteSequence',*seq)
    cab=m.CAB('PayloadCab')
    cab.append(str(app),app.name,'Payload')
    cab.commit(db)
    del db
    # Open a second, read-only view and verify actual packaging.
    db=m.OpenDatabase(str(mfile),m.MSIDBOPEN_READONLY)
    def rows(table,n):
        v=db.OpenView('SELECT * FROM '+table)
        v.Execute(None)
        while r:=v.Fetch():yield [r.GetString(i+1) for i in range(n)]
    assert db.GetSummaryInformation(0).GetProperty(1)==1252
    props=dict(rows('Property',2))
    assert props['ProductCode']==product and props['INPUT']==x and props['MODE']==op and props['ENGACER_STDOUT_SHA256']==claim
    dest=base/name
    run(seven,'x','-y',mfile,'-o'+str(dest),stdout=subprocess.DEVNULL)
    if name!='plain':
        assert list(rows('CustomAction',4))==[[action,str(code),source,'[MODE] [INPUT]']]
        assert [action,'NOT Installed','4201'] in list(rows('InstallExecuteSequence',3))
        assert (dest/('Binary.'+source)).read_bytes()==helper.read_bytes()
    run(seven,'x','-y',dest/'PayloadCab','-o'+str(dest/'extracted'),stdout=subprocess.DEVNULL)
    assert (dest/'extracted'/'Payload').read_bytes()==app.read_bytes()
    if name=="plain":action=source=code=None
    return dict(product=product,action=action,source=source,mode=op,type=code,input=x,output=y.decode('ascii'),digest=digest,claim=claim,sha256=sha(mfile.read_bytes()),bytes=mfile.stat().st_size,helper=sha(helper.read_bytes()) if action else None,payload=sha(app.read_bytes()))
if __name__=='__main__':
    if not __debug__ or not m.AMD64:raise RuntimeError('Use x64 Python 3.12 with assertions.')
    seven=sys.argv[1] if len(sys.argv)>1 else 'C:/Program Files/7-Zip/7z.exe'
    (w/'inputs').mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory() as d:
        base=Path(d)
        helper=base/'worker.exe'
        app=base/'signal.exe'
        build(base,w/'helper.c',helper)
        build(base,w/'app.c',app)
        assert run(app,'echo',capture_output=True).stdout.endswith(b' echo')
        cases={name:msi(base,name,helper,app) for name in ('success','second','exit7','mismatch','elevated','interrupt','plain')}
        (w/'fixtures.json').write_text(json.dumps(cases,indent=2)+'\n')
        print('Built',len(cases),'distinct packages')

