from build import *
import ctypes as c,json,os,sys,re,msilib as m
from msilib import schema
if not __debug__:raise RuntimeError('No -O')
class Action(c.Structure):
    _fields_=[(s,c.c_char_p) for s in ('name','condition','source','target')]+[('kind',c.c_uint),('sequence',c.c_uint)]
live={}
errors=[]
@c.CFUNCTYPE(c.c_void_p,c.c_void_p,c.c_size_t)
def allocate(_,n):
    buf=c.create_string_buffer(n)
    ptr=c.addressof(buf)
    live[ptr]=buf
    return ptr
@c.CFUNCTYPE(None,c.c_void_p,c.c_void_p)
def release(_,ptr):
    if ptr not in live:errors.append('invalid free')
    else:del live[ptr]
@c.CFUNCTYPE(None,c.c_char_p)
def fatal(text):
    print('Unexpected stop',text.decode(),flush=True)
    os._exit(15)
def attach(dll):
    lib=c.CDLL(str(dll))
    lib.init147(allocate,release,fatal)
    lib.action147.restype=c.POINTER(Action)
    lib.args36.restype=c.c_void_p
    return lib
def check(lib,key,b,mode,status,expected=None,props=None):
    digest=hashlib.sha256(b).digest()
    marker=lib.prepare(b,len(b),digest,mode)
    for k,v in (props or {}).items():assert lib.set147(k.encode(),v.encode())==0
    code=lib.runPlan()
    ptr=lib.args36()
    result=dict(mode=('preview','install')[mode],name=key,wrapper=marker,status=code)
    if ptr and ptr in live:
        index=lib.ordinal()
        a=lib.action147(index).contents
        result.update(machine=lib.machine(),index=index,action=a.name.decode(),sequence=a.sequence,source=a.source.decode(),args=c.string_at(ptr).decode(),ownedBytes=len(live[ptr]))
        assert lib.set147(b'VECTOR',b'changed')==0
        assert lib.runPlan()==87 and lib.args36()==ptr and result['args']==c.string_at(ptr).decode(), 'duplicate'
    lib.close147()
    assert not errors and not live, 'allocation'
    assert marker==(0 if key=='ordinary' else 1), key+'/wrapper'
    assert code==status, key+'/status'
    if expected is not None:
        assert ptr and 'args' in result, 'ownership'
        assert result['ownedBytes']>=len(result['args'].encode())+1
        for field,value in expected.items():assert result[field]==value, key+'/'+field
    else:assert not ptr,'retained arguments'
    print(json.dumps(result,sort_keys=True),flush=True)
def vendor(path,lib):
    packages={'firefox':'6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681','thunderbird':'c65166a95d33b6e8b677f15ab94aebe4c57e50ef3c87ae200e3833a74a33d7fb'}
    b=path.read_bytes()
    name=path.stem
    assert hashlib.sha256(b).hexdigest()==packages[name]
    db=m.OpenDatabase(str(path.resolve()),m.MSIDBOPEN_READONLY)
    def rows(table,n):
        view=db.OpenView('SELECT * FROM '+table)
        view.Execute(None)
        values=[]
        while (r:=view.Fetch()):values.append([r.GetString(i+1) for i in range(n)])
        view.Close()
        return values
    props=dict(rows('Property',2))
    steps=sorted(rows('InstallExecuteSequence',3),key=lambda r:int(r[2]))
    custom={k:(typ,src,target) for k,typ,src,target in rows('CustomAction',4)}
    for k in ['INSTALL_DIRECTORY_PATH','INSTALL_DIRECTORY_NAME','EXTRACT_DIR']:assert props[k]=='__DEFAULT__'
    print(json.dumps(dict(package=name,sha256=packages[name],steps=steps,custom=custom)),flush=True)
    for action,overrides in [('RunInstallNoDir',{}),('RunExtractOnly',{'EXTRACT_DIR':'Output'}),('RunInstallDirName',{'INSTALL_DIRECTORY_NAME':'Elsewhere'}),('RunInstallDirPath',{'INSTALL_DIRECTORY_PATH':'C:\\GuestApp'})]:
        typ,src,target=custom[action]
        assert typ=='3074' and src=='WrappedExe'
        index=next(i for i,row in enumerate(steps) if row[0]==action)
        exp=dict(machine=332,index=index,action=action,sequence=int(steps[index][2]),source=src,args=re.sub(r'\[(\w+)\]',lambda m:(props|overrides)[m[1]],target))
        for mode in [0,1]:check(lib,name,b,mode,0,exp,overrides)
    for key in ('Installed','REMOVE','REINSTALL'):check(lib,name,b,1,50,props={key:'1'})
def fixture(d,key):
    path=d/(key+'.msi')
    db=m.init_database(str(path),schema,'Sample',m.gen_uuid(),'1.0','QA')
    meta=db.GetSummaryInformation(2)
    meta.SetProperty(m.PID_CODEPAGE,1252)
    meta.SetProperty(m.PID_TEMPLATE,'x64;1033')
    meta.Persist()
    del meta
    m.add_data(db,'Property',[('VECTOR','Raindrop')])
    if key!='missing':m.add_data(db,'Binary',[('Payload',m.Binary(str(d/('bad.txt' if key=='invalid' else 'example.exe'))))])
    acts=[('StepOne',3074,'Payload','test [VECTOR]')]
    steps=[('InstallInitialize',None,1500),('StepOne','VECTOR = "Absent"' if key=='none' else 'VECTOR = "Raindrop"',1680),('InstallFinalize',None,6600)]
    if key in ['multiple','fallback']:
        acts.append(('StepTwo',3074,'Payload','other'))
        steps.append(('StepTwo','1' if key=='multiple' else '0',1700))
    if key in ('REMOVE','REINSTALL','Installed','_EngacerRemove147','_EngacerRemoveDone147'):
        acts.append(('Switch',51,key,'ALL'))
        steps.append(('Switch',None,1650))
    if key=='late':
        acts.append(('Change',51,'VECTOR','second'))
        steps.append(('Change',None,1700))
    if key=='launch':m.add_data(db,'LaunchCondition',[('0','Not eligible')])
    if key=='mixed':steps.append(('InstallFiles',None,4000))
    if key=='registry':m.add_data(db,'Registry',[('Row',1,'Software\\Example','a','text','Demo')])
    m.add_data(db,'CustomAction',acts)
    m.add_data(db,'InstallExecuteSequence',steps)
    db.Commit()
    del db
    return path.read_bytes()
def run(lib,d,inputs):
    if inputs:
        for name in ['firefox','thunderbird']:vendor(inputs/(name+'.msi'),lib)
    (d/'bad.txt').write_bytes(b'not a PE file')
    (d/'sample.c').write_text('void entry(void){}')
    subprocess.run(['clang','--target=x86_64-pc-windows-msvc','-ffreestanding','-c',d/'sample.c','-o',d/'sample.obj'],check=True)
    subprocess.run(['lld-link','/timestamp:0','/nodefaultlib','/subsystem:console','/entry:entry','/out:'+str(d/'example.exe'),d/'sample.obj'],check=True)
    ok=dict(machine=34404,index=1,action='StepOne',sequence=1680,source='Payload',args='test Raindrop')
    for key,status in [('fallback',0),('none',50),('multiple',50),('missing',193),('invalid',193),('mixed',50),('registry',50),('late',0),('launch',1603),('REMOVE',50),('REINSTALL',50),('Installed',50),('_EngacerRemove147',50),('_EngacerRemoveDone147',50)]:
        data=fixture(d,key)
        for mode in [0,1]:check(lib,key,data,mode,status,ok if status==0 else None)
    for mode in [0,1]:check(lib,'ordinary',(root/'third_party/7zip/7z2606-x64.msi').read_bytes(),mode,87)
if __name__=='__main__':
    with tempfile.TemporaryDirectory() as working:
        try:run(attach(Path(sys.argv[1])),Path(working),Path(sys.argv[2]) if len(sys.argv)>2 else None)
        except AssertionError as e:print('REJECTED',str(e),flush=True);sys.exit(9)
