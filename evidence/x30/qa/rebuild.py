"""Recompile all four probes and compare to their independently extracted MSI payloads."""
import tempfile,subprocess
from pathlib import Path
from fixtures import build,run
from verify import fixture,w,sha,need,struct
if not __debug__:raise RuntimeError('No -O')
for name in ('a','b'):
    data=fixture[name]
    with tempfile.TemporaryDirectory() as d:
        tmp=Path(d)
        msi=w/'inputs'/(name+'.msi')
        need(sha(msi.read_bytes())==data['sha256'],'package')
        import msilib
        db=msilib.OpenDatabase(str(msi),msilib.MSIDBOPEN_READONLY)
        def rows(query,fields):
            table=db.OpenView(query)
            table.Execute(None)
            while record:=table.Fetch():
                yield tuple(record.GetString(i+1) if t=='s' else record.GetInteger(i+1) for i,t in enumerate(fields))
            table.Close()
        attrs=dict(rows('SELECT `Component`, `Attributes` FROM `Component`','si'))
        need(attrs=={'Narrow':0,'Wide':256},'component attributes')
        authored=list(rows('SELECT `Root`, `Key`, `Name`, `Value`, `Component_` FROM `Registry`','issss'))
        expected=[(2,data['key'],data['valueName'],'#x'+data['values'][bits],component) for bits,component in [('32','Narrow'),('64','Wide')]]
        need(sorted(authored)==sorted(expected),'MSI registry rows')
        print(name,authored)
        seven='C:/Program Files/7-Zip/7z.exe'
        run(seven,'x','-y',msi,'-o'+str(tmp),stdout=subprocess.DEVNULL)
        run(seven,'x','-y',tmp/'PayloadCab','-o'+str(tmp/'extracted'),stdout=subprocess.DEVNULL)
        for i in range(2):
            path=build(tmp,name,i)
            b=(tmp/path).read_bytes()
            offset=struct.unpack_from('<I',b,60)[0]
            need(b[offset+24:offset+26]==(b'\x0b\x01' if i%2 else b'\x0b\x02'),'PE width')
            need(b==(tmp/'extracted'/('Payload'+str(i))).read_bytes() and
                 sha(b)==data['files'][path],'different '+path)
            print(name,path,sha(b))
        need(len(list((tmp/'extracted').iterdir()))==2,'unexpected file')
