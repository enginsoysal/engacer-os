"""Check the upstream ZIP and rebuild the independent control using LLVM."""
import sys,tempfile,zipfile,subprocess
from pathlib import Path
from fixtures import build,run
from verify import fixtures,w,sha,need,struct
archive=Path(sys.argv[1])
need(sha(archive.read_bytes())==fixtures['archive'],'archive mismatch')
with zipfile.ZipFile(archive) as z:
    for name,digest in fixtures['tool']['files'].items():need(sha(z.read(name))==digest,name)
    b=z.read('FASM.EXE')
    off=struct.unpack_from('<I',b,60)[0]
    need(b[:2]==b'MZ' and b[off:off+6]==b'PE\0\0L\x01' and b[off+24:off+26]==b'\x0b\x01','i386')
print('Original i386 EXE and license match installed hashes.')
with tempfile.TemporaryDirectory() as name:
    tmp=Path(name)
    msi=w/'inputs'/'peer.msi'
    need(sha(msi.read_bytes())==fixtures['peer']['sha256'],'control package')
    seven='C:/Program Files/7-Zip/7z.exe'
    run(seven,'x','-y',msi,'-o'+str(tmp),stdout=subprocess.DEVNULL)
    run(seven,'x','-y',tmp/'PayloadCab','-o'+str(tmp/'extracted'),stdout=subprocess.DEVNULL)
    build(tmp,tmp/'peer.exe',int(fixtures['seed'],16))
    b=(tmp/'peer.exe').read_bytes()
    need(b==(tmp/'extracted'/'Payload0').read_bytes() and sha(b)==fixtures['peer']['files']['peer.exe'],'control binary')
    print('Independent control rebuilt byte for byte.')
