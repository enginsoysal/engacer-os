"""Recreate healthy payloads and locate the one deliberately broken cabinet block."""
from pathlib import Path
import tempfile,json,msilib
from fixtures import build,final_block,w,sha,run,subprocess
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
        for field,key in [('ProductCode','product'),('ProductVersion','version')]:
            assert scalar("SELECT Value FROM Property WHERE Property='%s'"%field)==item[key]
        seven='C:/Program Files/7-Zip/7z.exe'
        run(seven,'x','-y',msi,'-o'+str(tmp),stdout=subprocess.DEVNULL)
        cabinet=tmp/'PayloadCab'
        original=bytearray(cabinet.read_bytes())
        if name=='a3':
            off=final_block(original)
            assert item['defect']['offset']==off and sha(original)!=item['cabinet']
            assert original[off+10]&6==6 and original[off+8:off+10]==b'CK'
            original[off+10]^=item['defect']['delta']
            original[off+2]^=item['defect']['delta']
            cabinet.write_bytes(original)
        assert sha(original)==item['cabinet']
        run(seven,'x','-y',cabinet,'-o'+str(tmp/'extracted'),stdout=subprocess.DEVNULL)
        for i,(leaf,digest) in enumerate(item['files'].items()):
            f=build(tmp,leaf,item['salt'],int(item['version'][0]))
            b=f.read_bytes()
            assert sha(b)==digest and b==(tmp/'extracted'/('Payload'+str(i))).read_bytes()
            print(name,leaf,len(b),digest)
        assert len(list((tmp/'extracted').iterdir()))==3

