from pathlib import Path
import tempfile,hashlib,json
from fixtures import build,w
with tempfile.TemporaryDirectory() as tmp:
    for i,leaf in enumerate(('startprobe.exe','same.exe','other.exe')):
        path=Path(tmp)/leaf
        build(Path(tmp),path,i)
        sha=hashlib.sha256(path.read_bytes()).hexdigest()
        pin=json.loads((w/'fixtures.json').read_bytes())['startprobe']['files'][leaf]
        if sha!=pin:raise ValueError((sha,pin))
        print(w.name,leaf,sha,'identical')
