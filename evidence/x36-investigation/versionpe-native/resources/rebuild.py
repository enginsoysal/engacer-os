from pathlib import Path
import tempfile,hashlib,json
from fixtures import build,w
from reference import oracle
with tempfile.TemporaryDirectory() as tmp:
    for name in ['vriqa.exe','plain.exe','bad.exe']:
        path=Path(tmp)/name
        build(Path(tmp),path,0)
        sha=hashlib.sha256(path.read_bytes()).hexdigest()
        pin=json.loads((w/'fixtures.json').read_bytes())['vriqa']['files'][name]
        if sha!=pin:raise ValueError((sha,pin))
        if name=='vriqa.exe':
            a=oracle(path)
            b=json.loads((w/'windows.json').read_bytes())
            assert a==b
        print(w.name,name,sha,'identical')
