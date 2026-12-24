"""Read the two original MSIs and create local controls. Do not execute or distribute the derived installers."""
from pathlib import Path
import tempfile,hashlib,json,sys,struct,subprocess,shutil,_msi
w=Path(__file__).resolve().parent
pins={'firefox':'6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681',
      'thunderbird':'c65166a95d33b6e8b677f15ab94aebe4c57e50ef3c87ae200e3833a74a33d7fb'}
def sha(f):
    with f.open('rb') as fp:return hashlib.file_digest(fp,'sha256').hexdigest()
def replace(f,source):
    db=_msi.OpenDatabase(str(f),_msi.MSIDBOPEN_TRANSACT)
    v=db.OpenView("DELETE FROM Binary WHERE Name = 'WrappedExe'")
    v.Execute(None)
    if source:
        v=db.OpenView("INSERT INTO Binary (Name,Data) VALUES (?,?)")
        r=_msi.CreateRecord(2)
        r.SetString(1,'WrappedExe')
        r.SetStream(2,str(source))
        v.Execute(r)
    db.Commit()
def actions(f):
    db=_msi.OpenDatabase(str(f),_msi.MSIDBOPEN_READONLY)
    v=db.OpenView('SELECT * FROM CustomAction')
    v.Execute(None)
    rows=[]
    while row:=v.Fetch():rows.append([row.GetString(k) for k in (1,2,3)])
    if len(rows)!=4 or any(row[1:]!=['3074','WrappedExe'] for row in rows):raise ValueError(rows)
    return sorted(rows)
def extract(archive,dest,member):
    subprocess.run([seven,'x','-y',str(archive),'-o'+str(dest),member],check=True,stdout=subprocess.DEVNULL)
    return dest/member
def report(f,dest):
    rec=dict(bytes=f.stat().st_size,sha256=sha(f),actions=actions(f))
    target=extract(f,dest,'Binary.WrappedExe')
    if not target.is_file():
        rec['stream']=None
        return rec
    with target.open('rb') as s:
        if s.read(2)!=b'MZ':raise ValueError('not MZ')
        s.seek(60)
        offset=int.from_bytes(s.read(4),'little')
        s.seek(offset)
        sig=s.read(4)
    if sig==b'PE\0\0':
        read=subprocess.check_output(['llvm-readobj','--file-header',str(target)]).decode()
        arch=next(l for l in read.splitlines() if l.startswith('Arch: ')).split(': ')[1]
    else:arch=None
    rec['stream']=dict(bytes=target.stat().st_size,sha256=sha(target),sig=sig.hex(),offset=offset,llvm=arch)
    return rec
def main():
    if not __debug__:raise RuntimeError('No -O')
    out=w/'inputs'
    out.mkdir()
    data={}
    with tempfile.TemporaryDirectory() as work:
        tmp=Path(work)
        for name,pin in pins.items():
            f=Path(sys.argv[1])/(name+'.msi')
            assert sha(f)==pin
            shutil.copyfile(f,out/f.name)
            data[name]=report(out/f.name,tmp/name)
            assert data[name]['stream']['llvm']=='i386'
        member='core/default-browser-agent.exe'
        binary=extract(tmp/'firefox/Binary.WrappedExe',tmp/'payload',member)
        bad=tmp/'invalid.bin'
        altered=bytearray(binary.read_bytes())
        offset=int.from_bytes(altered[60:64],'little')
        assert altered[offset:offset+4]==b'PE\0\0'
        altered[offset:offset+4]=b'XX\0\0'
        bad.write_bytes(altered)
        for name,s in [('x64',binary),('invalid',bad),('missing',None)]:
            control=out/(name+'.msi')
            shutil.copyfile(out/'firefox.msi',control)
            replace(control,s)
            d=report(control,tmp/name)
            data[name]=d
            assert d['actions']==data['firefox']['actions']
            if s:assert d['stream']['sha256']==sha(s)
            else:assert d['stream'] is None
        assert data['x64']['stream']['llvm']=='x86_64' and data['invalid']['stream']['llvm'] is None
    (w/'fixtures.json').write_bytes((json.dumps(data,indent=2)+'\n').encode())
    for name,r in data.items():print(name,r['bytes'],r['stream'])
if __name__=='__main__':
    seven=sys.argv[2] if len(sys.argv)>2 else r'C:\Program Files\7-Zip\7z.exe'
    main()
