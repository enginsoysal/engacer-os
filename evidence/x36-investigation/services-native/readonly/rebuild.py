from pathlib import Path
import tempfile,hashlib,json
from fixtures import build,w
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/'svqqa.exe'
    build(Path(tmp),path,0)
    sha=hashlib.sha256(path.read_bytes()).hexdigest()
    pin=json.loads((w/'fixtures.json').read_bytes())['svqqa']['files']['svqqa.exe']
    if sha!=pin:raise ValueError((sha,pin))
    print(w.name,sha,'identical')

    if w.name=='svq64':
        for nm in ('worker.exe','child.exe'):
            build(Path(tmp),Path(tmp)/nm,0)
            sha=hashlib.sha256((Path(tmp)/nm).read_bytes()).hexdigest()
            pin=json.loads((w/'fixtures.json').read_bytes())['svqqa']['files'][nm]
            if sha!=pin:raise ValueError(nm)
            print(w.name,nm,sha,'identical')
