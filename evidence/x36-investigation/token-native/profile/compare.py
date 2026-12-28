from pathlib import Path
import json,sys,hashlib
w=Path(__file__).parent
before=Path(sys.argv[1])
def sha(b):return hashlib.sha256(b).hexdigest()
def load(p):return json.loads(p.read_bytes())
def need(v):
 if not v:raise ValueError('comparison failed')
need(load(w/'native.json')['build']!=load(before/'native.json')['build'])
need((w/'probe.c').read_bytes()==(before/'probe.c').read_bytes())
challenge=(w/'challenge.bin').read_bytes()
need(challenge==(before/'challenge.bin').read_bytes())
for n in ('32','64'):
 a=before/('tkq'+n)
 b=w/('tkc'+n)
 initial=load(a/'fixtures.json')
 need(initial==load(b/'fixtures.json'))
 f=initial['tkqprobe']
 print(n,'identical PE',f['files']['tkqprobe.exe'],'identical MSI',f['sha256'],'identical challenge',sha(challenge))
 for report in ('report.bin','restart.bin'):
    old=(a/report).read_bytes()
    new=(b/report).read_bytes()
    need(challenge==old[64:192]==new[64:192] and len(old)==len(new)==640)
    diffs=[i for i in range(160) if i!=1 and old[i*4:i*4+4]!=new[i*4:i*4+4]]
    print(report,'changed DWORD indices excluding PID',diffs)
    need(diffs==([] if n=='32' else [77,91,92,94,95,96,97]))

