from pathlib import Path
import tempfile,hashlib,json
from fixtures import build,w
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/'atomicprobe.exe'
    build(Path(tmp),path,0)
    sha=hashlib.sha256(path.read_bytes()).hexdigest()
    pin=json.loads((w/'fixtures.json').read_bytes())['atomicprobe']['files']['atomicprobe.exe']
    if sha!=pin:raise ValueError((sha,pin))
    print(w.name,sha,'identical')


