from pathlib import Path
import tempfile,hashlib,json
from fixtures import build,w
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/'modprobe.exe'
    build(Path(tmp),path,0)
    sha=hashlib.sha256(path.read_bytes()).hexdigest()
    pin=json.loads((w/'fixtures.json').read_bytes())['modprobe']['files']['modprobe.exe']
    if sha!=pin:raise ValueError((sha,pin))
    print(w.name,sha,'identical')


    dll=hashlib.sha256((Path(tmp)/'marker.dll').read_bytes()).hexdigest()
    if dll!=json.loads((w/'fixtures.json').read_bytes())['modprobe']['files']['marker.dll']:raise ValueError(dll)
    print(w.name,dll,'identical')
