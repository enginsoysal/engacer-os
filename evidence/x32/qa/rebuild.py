"""Recompile all twelve probes and compare to their independently extracted MSI payloads."""
import tempfile,subprocess
from pathlib import Path
from fixtures import build,run,names
from verify import fixture,w,sha,need,struct
if not __debug__:raise RuntimeError('No -O')
for name in ('a','b'):
    data=fixture[name]
    with tempfile.TemporaryDirectory() as d:
        tmp=Path(d)
        msi=w/'inputs'/(name+'.msi')
        need(sha(msi.read_bytes())==data['sha256'],'package')
        seven='C:/Program Files/7-Zip/7z.exe'
        run(seven,'x','-y',msi,'-o'+str(tmp),stdout=subprocess.DEVNULL)
        run(seven,'x','-y',tmp/'PayloadCab','-o'+str(tmp/'extracted'),stdout=subprocess.DEVNULL)
        for i in range(6):
            path=build(tmp,name,i,data['salts'][i-2] if i>=2 else 0)
            b=(tmp/path).read_bytes()
            offset=struct.unpack_from('<I',b,60)[0]
            need(b[offset+24:offset+26]==(b'\x0b\x01' if i%2 else b'\x0b\x02'),'PE width')
            need(b==(tmp/'extracted'/('Payload'+str(i))).read_bytes() and
                 sha(b)==data['files'][path],'different '+path)
            print(name,path,sha(b))
        need(len(list((tmp/'extracted').iterdir()))==6,'unexpected file')
