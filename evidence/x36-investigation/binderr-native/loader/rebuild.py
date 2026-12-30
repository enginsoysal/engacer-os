from pathlib import Path
import tempfile,hashlib,json
from fixtures import build,w
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/'bndqa.exe'
    build(Path(tmp),path,0)
    sha=hashlib.sha256(path.read_bytes()).hexdigest()
    pin=json.loads((w/'fixtures.json').read_bytes())['bndqa']['files']['bndqa.exe']
    if sha!=pin:raise ValueError((sha,pin))
    print(w.name,sha,'identical')

    for nm in ('leaf.dll','tree.dll','nosym.dll','nodep.dll'):
        sha=hashlib.sha256((Path(tmp)/nm).read_bytes()).hexdigest()
        if sha!=json.loads((w/'fixtures.json').read_bytes())['bndqa']['files'][nm]:raise ValueError(nm)
        print(nm,sha,'identical')
