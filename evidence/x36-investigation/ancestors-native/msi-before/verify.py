"""Replay a time-limited observation. This must not certify installation."""
from pathlib import Path
import json,hashlib
d=Path(__file__).parent
doc=json.loads((d/'observation.json').read_bytes())
log=(d/'guest.log').read_text('utf8',errors='replace')
def check(v,s):
    if not v: raise ValueError(s)
def replay(x,trace):
    check(x['build']=='b4fc161bf22da66b6699aa00b03d0f59' and x['build'] in trace,'build')
    check(x['target']=='/Users/Owner/Downloads/Firefox Setup 160.0.1.msi','path')
    for snapshot in (x['before'],x['review']['disk'],x['stage']['disk'],x['after']):
        check(snapshot['msi']=='6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681','MSI')
    check(12015 in x['review']['buttons'] and 12017 in x['stage']['buttons'],'actions')
    staged=[v for k,v in x['stage']['disk']['hashes'].items() if '/InstallerStage/' in k]
    check(staged==[dict(size=95785328,sha256='a33f62ee551ff8308edee0eb4078a14e3190d6da230c735317b1f390662c1816',exactPayload=True)],'stream')
    check(len(x['added'])==116 and set(x['added'])==set(x['after']['files'])-set(x['before']['files']),'snapshot')
    check(trace.count('PE32_APP path=')==1,'entry')
    tail=trace.split('PE32_APP path=')[1]
    check('PE32_RESULT36 api=WriteFile result=0x0000000000000001' in tail,'writes')
    check('M8_JOB_DONE' not in tail and 'M8_JOB_FAILED' not in tail and 'M142_CHILD_EXIT' not in tail,'unfinished')
replay(doc,log)
for bad in (log.replace('PE32_APP path=','missing'),log.replace('api=WriteFile','missing'),log+'M8_JOB_DONE'):
    try:replay(doc,bad)
    except ValueError:continue
    raise ValueError('mutation accepted')
print('Time-limited extraction only. Three mutations rejected.')
