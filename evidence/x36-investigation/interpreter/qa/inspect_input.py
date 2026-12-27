from pathlib import Path
import tempfile,hashlib,subprocess,sys,json,pefile,msilib
if not __debug__:raise RuntimeError('No -O')
w=Path(__file__).resolve().parent
msi=Path(sys.argv[1]).resolve()
v=json.loads((w/'vendor-check.json').read_bytes())
src=msi.read_bytes()
assert hashlib.sha256(src).hexdigest()==v['sha256'] and hashlib.sha512(src).hexdigest()==v['sha512']
db=msilib.OpenDatabase(str(msi),msilib.MSIDBOPEN_READONLY)
view=db.OpenView("SELECT Type,Source FROM CustomAction WHERE Action='RunInstallNoDir'")
view.Execute(None)
row=view.Fetch()
assert row.GetInteger(1)==3074 and row.GetString(2)=='WrappedExe' and not view.Fetch()
view.Close()
with tempfile.TemporaryDirectory() as t:
    subprocess.run(['C:/Program Files/7-Zip/7z.exe','x','-y',msi,'Binary.WrappedExe','-o'+t],check=True,stdout=subprocess.DEVNULL)
    raw=(Path(t)/'Binary.WrappedExe').read_bytes()
    digest=hashlib.sha256(raw).hexdigest()
    assert digest=='a33f62ee551ff8308edee0eb4078a14e3190d6da230c735317b1f390662c1816'
    p=pefile.PE(data=raw,fast_load=True)
    p.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_IMPORT']])
    o=p.OPTIONAL_HEADER
    result=dict(msi=v['sha256'],stream='Binary.WrappedExe',sha256=digest,length=len(raw),machine=p.FILE_HEADER.Machine,magic=o.Magic,
                image=o.SizeOfImage,entry=o.AddressOfEntryPoint,imports=[dict(dll=d.dll.decode(),names=[i.name.decode() if i.name else '#'+str(i.ordinal) for i in d.imports]) for d in p.DIRECTORY_ENTRY_IMPORT])
    print(result)
    (w/'input.json').write_text(json.dumps(result,indent=2)+'\n')
