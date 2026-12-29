from pathlib import Path
import json,sys,hashlib,struct
def read(p):return json.loads(p.read_bytes())
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
older=Path(sys.argv[1])
newer=Path(__file__).parent
before,after=(read(p/'native.json') for p in (older,newer))
assert before['source']==after['source']
for k in ('profile','profile_sha256','esp_trimmed'):
    assert before[k]!=after[k],k
for n in ('probe.c','fixtures.py','challenge.bin','sdk.c'):
    assert digest(older/n)==digest(newer/n)
for abi in ('apv32','apv64'):
    a,b=older/abi,newer/abi
    assert read(a/'fixtures.json')==read(b/'fixtures.json')
    for r in ('report.bin','restart.bin'):
        old,new=[struct.unpack('<408I',(p/r).read_bytes()) for p in (a,b)]
        changes={i for i in range(408) if old[i]!=new[i]}-{1,5,14,94}
        expected={9}
        for off in (12,92):
            expected.update(off+i for i in (3,4,5,7,9,10,11))
        for off in (172,248,324):
            expected.update(off+i for i in (2,3,4))
        assert changes==expected,changes^expected
        print(abi,r,'same input files, expected profile fields and worker result differ',len(expected))

