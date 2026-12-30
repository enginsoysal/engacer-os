from pathlib import Path
import tempfile,hashlib,json
from fixtures import build,w
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/'lstqa.exe'
    build(Path(tmp),path,0)
    sha=hashlib.sha256(path.read_bytes()).hexdigest()
    pin=json.loads((w/'fixtures.json').read_bytes())['lstqa']['files']['lstqa.exe']
    if sha!=pin:raise ValueError((sha,pin))
    print(w.name,sha,'identical')

    sha=hashlib.sha256((Path(tmp)/'leaf.dll').read_bytes()).hexdigest()
    pin=json.loads((w/'fixtures.json').read_bytes())['lstqa']['files']['leaf.dll']
    if sha!=pin:raise ValueError((sha,pin))
    print(w.name,'DLL',sha,'identical')
