from pathlib import Path
import tempfile,hashlib,sys,subprocess,msilib,json
w=Path(__file__).resolve().parent
src=Path(sys.argv[1]).resolve()
if not __debug__:raise RuntimeError('No -O')
def sha(b):return hashlib.sha256(b).hexdigest()
msi=sha(src.read_bytes())
assert msi==json.loads((w/'vendor-check.json').read_bytes())['sha256']
db=msilib.OpenDatabase(str(src),msilib.MSIDBOPEN_READONLY)
def rows(query,n):
    v=db.OpenView(query)
    v.Execute(None)
    data=[]
    while (r:=v.Fetch()):
        data.append([r.GetString(i+1) for i in range(n)])
    v.Close()
    return data
product,=rows("SELECT `Value` FROM `Property` WHERE `Property`='ProductCode'",1)
name,kind,key,args=rows("SELECT `Action`,`Type`,`Source`,`Target` FROM `CustomAction` WHERE `Action`='RunInstallNoDir'",4)[0]
seq,=rows("SELECT `Sequence` FROM `InstallExecuteSequence` WHERE `Action`='RunInstallNoDir'",1)
assert key=='WrappedExe'
import re
props=dict(rows('SELECT * FROM Property',2))
used={k:props[k] for k in re.findall(r'\[(\w+)\]',args)}
expanded=re.sub(r'\[(\w+)\]',lambda m:used[m[1]],args)
with tempfile.TemporaryDirectory() as tmp:
    stream='Binary.'+key
    subprocess.run(['C:/Program Files/7-Zip/7z.exe','x','-y',src,stream,'-o'+tmp],stdout=subprocess.DEVNULL,check=True)
    b=(Path(tmp)/stream).read_bytes()
    pe=int.from_bytes(b[60:64],'little')
    assert b[pe:pe+6]==b'PE\0\0\x4c\x01'
    r=dict(msi=msi,product=product[0],name=name,kind=int(kind),key=key,sequence=int(seq[0]),args=args,properties=used,expanded=expanded,argsBytes=len(expanded.encode()),streamBytes=len(b),stream=sha(b))
    (w/'reference.json').write_text(json.dumps(r,indent=2)+'\n')
    print(r)
