"""Compare independent QA kits for the two profile builds after running both verifiers."""
from pathlib import Path
import hashlib,json
root=Path(__file__).parent
for arch in ('apv32','apv64'):
    a,b=[root / kit / arch for kit in ('profiles','profiles10')]
    def fixture(folder):
        record=json.loads((folder/'fixtures.json').read_bytes())
        if hashlib.sha256((folder/'inputs/challenge.bin').read_bytes()).hexdigest()!=record['challenge']:
            raise ValueError('challenge hash')
        return record
    before=fixture(a)
    if before!=fixture(b):raise ValueError('different QA inputs')
    for output in ('report.bin','restart.bin'):
        if (a/output).read_bytes()==(b/output).read_bytes():raise ValueError('unchanged report')
    print(arch,before['apvqa']['sha256'],before['apvqa']['files'],before['challenge'])
