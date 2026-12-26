"""Recompile all four probes and match the original MSI payload by position and content."""
import tempfile,subprocess
from pathlib import Path
from fixtures import build,run
from verify import fixture,w,sha,need,struct
if not __debug__:raise RuntimeError('No -O')
with tempfile.TemporaryDirectory() as name:
    tmp=Path(name)
    msi=w/'inputs'/'mixed.msi'
    need(sha(msi.read_bytes())==fixture['sha256'],'package')
    seven='C:/Program Files/7-Zip/7z.exe'
    run(seven,'x','-y',msi,'-o'+str(tmp),stdout=subprocess.DEVNULL)
    run(seven,'x','-y',tmp/'PayloadCab','-o'+str(tmp/'extracted'),stdout=subprocess.DEVNULL)
    index=0
    for bits in (32,64):
        for kind in ('parent','child'):
            filename=build(tmp,bits,kind,fixture['cases'][str(bits)])
            b=(tmp/filename).read_bytes()
            offset=struct.unpack_from('<I',b,60)[0]
            need(b[offset+24:offset+26]==(b'\x0b\x01' if bits==32 else b'\x0b\x02'),'PE width')
            need(b==(tmp/'extracted'/('Payload'+str(index))).read_bytes() and
                 sha(b)==fixture['files'][filename],'different '+filename)
            index+=1
            print(filename,sha(b))
    need(len(list((tmp/'extracted').iterdir()))==index,'unexpected file')

