import json,secrets,uuid,sys,hashlib
from pathlib import Path
import msilib as m
from msilib import schema
sys.path.insert(0,str(Path('tests/m14').resolve()))
from generation1410_probe_build import build,command,pinned_tools,ROOT

def guid():return '{'+str(uuid.uuid4()).upper()+'}'
def sha(file):return hashlib.sha256(file.read_bytes()).hexdigest()
def package(out,label,key,entries):
    path=out/(label+'.msi')
    cab=out/(label+'.cab')
    m.FCICreate(str(cab),[(str(source),'part'+str(j)) for j,source in enumerate(entries.values())])
    db=m.init_database(str(path),schema,label,key,'1.0.0','QA')
    def add(name,*rows):m.add_data(db,name,list(rows))
    add('Directory',('TARGETDIR',None,'SourceDir'),('ProgramFiles64Folder','TARGETDIR','PFiles'),('INSTALLDIR','ProgramFiles64Folder',label))
    add('Feature',('Main',None,'Main',None,1,1,'INSTALLDIR',0))
    add('Component',('Payload',guid(),'INSTALLDIR',256,None,'part0'))
    add('FeatureComponents',('Main','Payload'))
    add('File',*(('part'+str(j),'Payload',leaf,source.stat().st_size,'1.2.3.4' if leaf.endswith('.dll') else None,None,0,j+1) for j,(leaf,source) in enumerate(entries.items())))
    add('Media',(1,len(entries),None,'#files',None,None))
    m.add_stream(db,'files',str(cab))
    seq='CostInitialize FileCost CostFinalize InstallValidate InstallInitialize ProcessComponents RemoveFiles InstallFiles RegisterProduct PublishFeatures PublishProduct InstallFinalize'
    add('InstallExecuteSequence',*((a,None,100*j) for j,a in enumerate(seq.split(),1)))
    si=db.GetSummaryInformation(1);si.SetProperty(1,1252);si.Persist();db.Commit()
    del si,db
    return dict(guid=key,msi=sha(path),files={k:sha(v) for k,v in entries.items()})
def make(out):
    out.mkdir(exist_ok=True,parents=True)
    name='plug'+secrets.token_hex(4)+'.dll'
    source=Path(__file__).with_name('reader.c').resolve()
    run=build(out/'exe',source=source,extra_flags=('-DDLLNAME=L"'+name+'"',),kernel_exports=('LoadLibraryW','GetProcAddress'))
    tools=pinned_tools()
    cc,link=tools['clang'],tools['lld-link']
    rc=out/'file.rc'
    rc.write_text("1 VERSIONINFO\nFILEVERSION 1,2,3,4\nPRODUCTVERSION 1,2,3,4\nBEGIN\nEND\n")
    command(['llvm-rc','/fo'+str(out/'file.res'),rc])
    values={}
    def dll(label):
        x=secrets.randbelow(0x7fffffff)+1
        assert x not in values.values()
        values[label]=x
        p=out/label;p.mkdir()
        obj=p/'file.obj'
        command([cc,"--target=x86_64-pc-windows-msvc","-O2",f"-DBUNDLE_IDENTITY={x}u","-c",ROOT/"tests/m14/private1410_dll.c","-o",obj])
        command([link,"/dll","/noentry","/nodefaultlib","/timestamp:0","/out:"+str(p/name),obj,out/'file.res'])
        return p/name
    own=dll('own')
    peer=dll('peer')
    def fixed(symbol):
        obj=out/(symbol+'.obj')
        exe=out/(symbol+'.exe')
        definition=out/(symbol+'.def')
        library=out/(symbol+'.lib')
        definition.write_text('LIBRARY '+name+'\nEXPORTS\n'+symbol+'\n')
        command([link,'/lib','/machine:x64','/def:'+str(definition),'/out:'+str(library)])
        command([cc,'--target=x86_64-pc-windows-msvc','-O2','-DSTATIC_IMPORT','-DBundleIdentity='+symbol,'-ffreestanding','-c',source,'-o',obj])
        command([link,'/nodefaultlib','/timestamp:0','/subsystem:console','/entry:entry','/dynamicbase','/fixed:no','/out:'+str(exe),obj,out/'exe/kernel32.lib',library])
        return exe
    payload={'probe.exe':run,'required.exe':fixed('BundleIdentity'),'bad.exe':fixed('NoSuchExport')}
    data=dict(values=values,name=name)
    data['alpha']=package(out,'alpha',guid(),payload)
    data['beta']=package(out,'beta',guid(),{**payload,name:peer})
    data['gamma']=package(out,'gamma',guid(),{name:own})
    (out/'fixtures.json').write_text(json.dumps(data,indent=2))
    return data
if __name__=='__main__':print(make(Path(sys.argv[1]).resolve()))
