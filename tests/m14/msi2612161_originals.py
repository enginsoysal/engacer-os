"""Audit original CFB streams and offline Windows expand output. Requires Python 3.10 and olefile."""
import hashlib
import json
import msilib
from pathlib import Path
import subprocess
import struct
import sys
import olefile

def sha(data):
    return hashlib.sha256(data).hexdigest()

def inspect(path):
    digest=sha(path.read_bytes())
    allowed={'0041a25845bc8c399b42d20f836616cb0b7020a8605348c089563bbc0c023356',
             '47ab5f495f4f0523673282cc1263a1b9d7ed877a941ef78a7220c78d6da1cded'}
    if digest not in allowed:
        raise ValueError("Unexpected original MSI")
    expanded=path.parent/(path.stem+'-inspect')
    db=msilib.OpenDatabase(str(path),0)
    platform=db.GetSummaryInformation(0).GetProperty(7).decode()
    assert platform.split(';')[0]=='x64'
    view=db.OpenView("SELECT * FROM File")
    view.Execute(None)
    files={}
    while (row:=view.Fetch()):
        key=row.GetString(1).rstrip(chr(46))
        assert key not in files
        files[key]=(row.GetString(3).split('|')[-1],row.GetInteger(4))
    images=[]
    def check(name,data):
        if data[:2]!=b'MZ':
            assert not name.lower().endswith(('.exe','.dll','.sys','.ocx'))
            return
        start=struct.unpack_from('<I',data,60)[0]
        assert data[start:start+4]==b'PE\0\0'
        machine=struct.unpack_from('<H',data,start+4)[0]
        assert machine==0x8664,(name,hex(machine))
        images.append(dict(name=name,machine=hex(machine),bytes=len(data),sha256=sha(data)))
    cabinets=[]
    with olefile.OleFileIO(str(path)) as package:
        for index,stream in enumerate(package.listdir()):
            data=package.openstream(stream).read()
            check('stream-'+str(index),data)
            if data.startswith(b'MSCF'):
                cab=path.parent/(path.stem+str(index)+'.cab')
                if not cab.exists():
                    cab.write_bytes(data)
                assert cab.read_bytes()==data
                if not expanded.exists():
                    expanded.mkdir()
                    subprocess.run(['expand.exe',str(cab),'-F:*',str(expanded)],check=True,capture_output=True)
                cabinets.append(dict(file=cab.name,sha256=sha(data)))
    assert len(cabinets)==1
    expanded=path.parent/(path.stem+'-inspect')
    assert set(files)=={entry.name for entry in expanded.iterdir()}
    for key,(name,size) in sorted(files.items()):
        data=(expanded/key).read_bytes()
        assert len(data)==size
        check(name,data)
    assert images
    return dict(name=path.name,sha256=digest,bytes=path.stat().st_size,platform=platform,
                file_rows=len(files),expanded_bytes=sum(size for _,size in files.values()),
                cabinets=cabinets,pe_images=images)

if __name__=='__main__':
    print(json.dumps([inspect(Path(path).resolve()) for path in sys.argv[1:]],indent=2))
