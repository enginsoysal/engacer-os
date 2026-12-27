"""Compare the MSI payload with the rebuilt program and all generated data."""
from pathlib import Path
import tempfile,json,msilib
from fixtures import build,w,sha,run,subprocess
if not __debug__:raise RuntimeError('No -O')
data=json.loads((w/'fixtures.json').read_bytes())
for name,item in data.items():
    with tempfile.TemporaryDirectory() as d:
        tmp=Path(d)
        msi=w/'inputs'/(name+'.msi')
        assert sha(msi.read_bytes())==item['sha256']
        db=msilib.OpenDatabase(str(msi),msilib.MSIDBOPEN_READONLY)
        def scalar(sql):
            view=db.OpenView(sql)
            view.Execute(None)
            value=view.Fetch().GetString(1)
            assert not view.Fetch()
            view.Close()
            return value
        assert scalar("SELECT ComponentId FROM Component WHERE Component='Main'")==item['component']
        assert scalar("SELECT Value FROM Registry WHERE Name='Value'")=='#x'+item['value']
        assert scalar("SELECT Action FROM InstallExecuteSequence WHERE Action='RemoveRegistryValues'")=="RemoveRegistryValues"
        assert scalar("SELECT Action FROM InstallExecuteSequence WHERE Action='WriteRegistryValues'")=="WriteRegistryValues"
        assert scalar("SELECT `Key` FROM Registry WHERE Name='Value'")==r'Software\Field'
        for field,key in [('ProductCode','product'),('ProductVersion','version')]:
            assert scalar("SELECT Value FROM Property WHERE Property='%s'"%field)==item[key]
        seven='C:/Program Files/7-Zip/7z.exe'
        run(seven,'x','-y',msi,'-o'+str(tmp),stdout=subprocess.DEVNULL)
        cabinet=tmp/'PayloadCab'
        original=bytearray(cabinet.read_bytes())
        assert sha(original)==item['cabinet']
        run(seven,'x','-y',cabinet,'-o'+str(tmp/'extracted'),stdout=subprocess.DEVNULL)
        for i,(leaf,digest) in enumerate(item['files'].items()):
            f=build(tmp,leaf,item['salt'])
            b=f.read_bytes()
            assert sha(b)==digest and b==(tmp/'extracted'/('Payload'+str(i))).read_bytes()
            print(name,leaf,len(b),digest)
        assert len(list((tmp/'extracted').iterdir()))==3



