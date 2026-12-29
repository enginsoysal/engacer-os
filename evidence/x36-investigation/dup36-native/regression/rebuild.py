from pathlib import Path
import tempfile,hashlib,json
from fixtures import build,w
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/'mchqa.exe'
    build(Path(tmp),path,0)
    sha=hashlib.sha256(path.read_bytes()).hexdigest()
    pin=json.loads((w/'fixtures.json').read_bytes())['mchqa']['files']['mchqa.exe']
    if sha!=pin:raise ValueError((sha,pin))
    print(w.name,sha,'identical')

    build(Path(tmp),Path(tmp)/'child.exe',0)
    sha=hashlib.sha256((Path(tmp)/'child.exe').read_bytes()).hexdigest()
    pin=json.loads((w/'fixtures.json').read_bytes())['mchqa']['files']['child.exe']
    if sha!=pin:raise ValueError((sha,pin))
    print(w.name,'child',sha,'identical')
