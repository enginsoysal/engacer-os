from pathlib import Path
import tempfile,hashlib,json
from fixtures import build,w
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/'envqa.exe'
    build(Path(tmp),path,0)
    sha=hashlib.sha256(path.read_bytes()).hexdigest()
    pin=json.loads((w/'fixtures.json').read_bytes())['envqa']['files']['envqa.exe']
    if sha!=pin:raise ValueError((sha,pin))
    print(w.name,sha,'identical')
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/'child.exe'
    build(Path(tmp),path,0)
    sha=hashlib.sha256(path.read_bytes()).hexdigest()
    pin=json.loads((w/'fixtures.json').read_bytes())['envqa']['files']['child.exe']
    if sha!=pin:raise ValueError((sha,pin))
    print(w.name,sha,'identical')
