from build import *
import sys,json
if not __debug__:raise RuntimeError('No -O')
vendor=Path(sys.argv[1]).resolve()
files=[*map(lambda s:src/s,['msi-plan147.c','msi-plan147.h','msi_db.c','msi-cost147.c']),root/'tests/m14/plan147_host.c',root/'runtime/sha256.c']
def digests():
    return {p.relative_to(root).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in files}
initial=digests()
print(json.dumps(initial,sort_keys=True),flush=True)
cases=[
 ('forget late maintenance properties','supplied147(plan,"REMOVE")','msip_get147(&plan->properties,"REMOVE")[0]','REMOVE/status'),
 ('skip false condition','if(condition==MSIC_FALSE147)continue;','if(condition==MSIC_FALSE147&&0)continue;','fallback/status'),
 ('accept multiple actions','if(count==1){','if(count>=1){','multiple/status'),
 ('wrong architecture','?0x8664:0;','?0x14c:0;','fallback/machine'),
 ('wrong action index','(unsigned)(a-plan->actions);','(unsigned)(a-plan->actions)+1;','fallback/index'),
 ('accept missing stream','?0x8664:0;','?0x8664:0x8664;','missing/status'),
 ('drop mixed table check','if(t.rows)return 50;','if(t.rows&&0)return 50;','registry/status'),
 ('ignore launch condition','if(result==MSIC_FALSE147)return 1603;','if(result==MSIC_FALSE147&&0)return 1603;','launch/status'),
 ('leak arguments','if(plan->exe_arguments36)free8(plan->exe_arguments36);','','allocation'),
 ('release retained arguments','steps[0].arguments=0;','','allocation'),
 ('corrupt argument','steps[0].arguments=0;','steps[0].arguments[0]=33;steps[0].arguments=0;','fallback/args'),
]
with tempfile.TemporaryDirectory() as working:
    tmp=Path(working)
    dll=compile_probe(tmp)
    cmd=[sys.executable,'-B',w/'check.py',dll]
    observed=subprocess.run([*cmd,vendor],stdout=subprocess.PIPE,text=True)
    print(observed.stdout,end='',flush=True)
    if observed.returncode:raise SystemExit(observed.returncode)
    lines=[json.loads(line) for line in observed.stdout.splitlines()]
    checks=[row for row in lines if 'mode' in row]
    assert len(checks)==52
    for name,old,new,expected in cases:
        compile_probe(tmp,(old,new))
        p=subprocess.run(cmd,stdout=subprocess.PIPE,text=True)
        end=p.stdout.strip().splitlines()[-1]
        print('mutation',name,p.returncode,end,flush=True)
        if p.returncode!=9 or end!='REJECTED '+expected:raise RuntimeError(name)
assert initial==digests()
print('OBSERVED',len(checks),'sessions with all tracked allocations released and no unexpected adapter calls')
print('REJECTED',len(cases),'compiled source mutations')
