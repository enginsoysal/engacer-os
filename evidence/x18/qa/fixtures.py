"""Produce disposable test copies. Do not execute or distribute the derived MSIs."""
from pathlib import Path
import tempfile,hashlib,json,sys,subprocess,shutil,_msi,secrets
w=Path(__file__).resolve().parent
pins={'firefox':'6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681',
      'thunderbird':'c65166a95d33b6e8b677f15ab94aebe4c57e50ef3c87ae200e3833a74a33d7fb'}
def sha(f):
    with f.open('rb') as fp:return hashlib.file_digest(fp,'sha256').hexdigest()
def patch(f,kind):
    db=_msi.OpenDatabase(str(f),_msi.MSIDBOPEN_TRANSACT)
    def sql(text,*params):
        v=db.OpenView(text)
        r=_msi.CreateRecord(len(params))
        for i,value in enumerate(params,1):
            if type(value)==int:r.SetInteger(i,value)
            else:r.SetString(i,value)
        v.Execute(r)
    def extra(action,code,source,target,cond,seq):
        sql("INSERT INTO "+chr(96)+"CustomAction"+chr(96)+" (Action,Type,Source,Target) VALUES (?,?,?,?)",action,code,source,target)
        sql("INSERT INTO InstallExecuteSequence (Action,Condition,Sequence) VALUES (?,?,?)",action,cond,seq)
    def prop(name,value):
        sql('UPDATE Property SET Value = ? WHERE Property = ?',value,name)
    def cond(name,value):
        sql('UPDATE InstallExecuteSequence SET Condition = ? WHERE Action = ?',value,name)
    def token():return secrets.token_hex(4+secrets.randbelow(5))
    if kind=='swap':
        prop('INSTALL_DIRECTORY_NAME','App Name '+token())
    elif kind=='none':
        for name in ['RunInstallDirName','RunInstallDirPath','RunExtractOnly','RunInstallNoDir']:cond(name,'0')
    else: raise ValueError(kind)
    db.Commit()
def inspect(f,tmp):
    db=_msi.OpenDatabase(str(f),_msi.MSIDBOPEN_READONLY)
    def rows(name,n):
        v=db.OpenView('SELECT * FROM '+name)
        v.Execute(None)
        while r:=v.Fetch():yield [r.GetString(i+1) for i in range(n)]
    props=dict(rows('Property',2))
    actions={a[0]:a[1:] for a in rows('CustomAction',4)}
    seq=sorted([row for row in rows('InstallExecuteSequence',3) if row[0] in actions],key=lambda row:int(row[2]))
    dest=tmp/f.stem
    subprocess.run([seven,'x','-y',str(f),'-o'+str(dest),'Binary.WrappedExe'],check=True,stdout=subprocess.DEVNULL)
    return dict(sha256=sha(f),bytes=f.stat().st_size,properties=props,actions=actions,sequence=seq,stream=sha(dest/'Binary.WrappedExe'),stream_bytes=(dest/'Binary.WrappedExe').stat().st_size)
if __name__=='__main__':
    if not __debug__:raise RuntimeError('No -O')
    seven=sys.argv[2] if len(sys.argv)>2 else r'C:\Program Files\7-Zip\7z.exe'
    out=w/'inputs'
    out.mkdir()
    data={}
    with tempfile.TemporaryDirectory() as tmp:
        for name,pin in pins.items():
            f=Path(sys.argv[1])/(name+'.msi')
            assert sha(f)==pin
            shutil.copyfile(f,out/f.name)
            data[name]=inspect(out/f.name,Path(tmp))
        for name in ['swap','none']:
            f=out/(name+'.msi')
            shutil.copyfile(out/'firefox.msi',f)
            patch(f,name)
            data[name]=inspect(f,Path(tmp))
            assert data[name]['stream']==data['firefox']['stream']
            print(name,data[name]['sha256'])
    (w/'fixtures.json').write_bytes((json.dumps(data,indent=2)+'\n').encode())

