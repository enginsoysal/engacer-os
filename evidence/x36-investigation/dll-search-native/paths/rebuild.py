from pathlib import Path
import tempfile,hashlib,json
from fixtures import build,w
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/'dldprobe.exe'
    build(Path(tmp),path,0)
    sha=hashlib.sha256(path.read_bytes()).hexdigest()
    pin=json.loads((w/'fixtures.json').read_bytes())['dldprobe']['files']['dldprobe.exe']
    if sha!=pin:raise ValueError((sha,pin))
    print(w.name,sha,'identical')

    for dll in ('peer.dll','marker.dll'):
        sha=hashlib.sha256((Path(tmp)/dll).read_bytes()).hexdigest()
        if sha!=json.loads((w/'fixtures.json').read_bytes())['dldprobe']['files'][dll]:raise ValueError(dll)
        print(dll,sha,'identical')
