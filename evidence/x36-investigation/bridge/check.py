"""Verify the recorded negative observations, not the X36 acceptance test."""
from pathlib import Path
import hashlib,json,re
d=Path(__file__).resolve().parent
def require(test,where):
    if not test:raise ValueError(where)
for path in ('qa','crt','dev2','dev3','dev4','dev5'):
    for row in (d/path/'SHA256SUMS').read_text().splitlines():
        sha,name=row.split(None,1)
        require(hashlib.sha256((d/path/name).read_bytes()).hexdigest()==sha,(path,name))
for name,missing,exitcode,job in [('dev2','RaiseException',50,50),('dev3','RaiseException',0,2),
                                  ('dev4','memcpy',0,2),('dev5','_CxxThrowException',0,2)]:
    folder=d/name
    obs=json.loads((folder/'observation.json').read_bytes())
    require(obs['proof']['source_sha256']==obs['proof']['clone_sha256'],name)
    require(obs['before']['msi']==obs['after']['msi']==obs['sha256']=='6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681',name)
    payload=[x for k,x in obs['stage']['disk']['hashes'].items() if '/InstallerStage/' in k]
    require(payload==[dict(size=95785328,sha256='a33f62ee551ff8308edee0eb4078a14e3190d6da230c735317b1f390662c1816',exactPayload=True)],name)
    require(12017 in obs['stage']['buttons'] and 12017 not in obs['review']['buttons'],name)
    require(not obs['installed'] and not any(k.startswith('/Applications/Windows/') or '/InstallerStage/' in k for k in obs['after']['files']),name)
    raw=(folder/'guest.log').read_text(errors='replace')
    require('M7_DESKTOP_READY build='+obs['build'] in raw,name)
    launch=re.split(r'M8_CPL3_CREATED command=0x0*3 pid=0x0*9\b',raw)
    require(len(launch)==2,name)
    require('M142_ROOT_EXIT pid=0x0000000000000009 code=0x%016x'%exitcode in launch[1],name)
    require('M8_JOB_FAILED code=0x%016x'%job in launch[1] and 'M8_JOB_DONE' not in launch[1],name)
    driver=(folder/'driver.log').read_text()
    require('Missing x86 adapter: '+missing in driver,name)
    require(not re.search(r'\b1117\b|\b0x0*45d\b',raw+driver,re.I),name)
    print(name,missing,'exit',exitcode,'job failed',job,'no product, no temporary helper, no 1117 logged')
print('Recorded failures confirmed. No fresh guest execution. X36 remains open.')
