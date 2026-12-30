"""Replay a failed installation observation. This must not certify installation."""
from pathlib import Path
import json,hashlib,gzip
d=Path(__file__).parent
doc=json.loads((d/'observation.json').read_bytes())
log=gzip.decompress((d/"guest.log.gz").read_bytes()).decode("utf8")
def check(v,s):
    if not v: raise ValueError(s)
def replay(x,trace):
    check(x['build']=='8239580c504ab14be2da2ab1f0b46ea3' and x['build'] in trace,'build')
    check(x['target']=='/Users/Owner/Downloads/Firefox Setup 160.0.1.msi','path')
    for snapshot in (x['before'],x['review']['disk'],x['stage']['disk'],x['after']):
        check(snapshot['msi']=='6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681','MSI')
    check(12015 in x['review']['buttons'] and 12017 in x['stage']['buttons'],'actions')
    staged=[v for k,v in x['stage']['disk']['hashes'].items() if '/InstallerStage/' in k]
    check(staged==[dict(size=95785328,sha256='a33f62ee551ff8308edee0eb4078a14e3190d6da230c735317b1f390662c1816',exactPayload=True)],'stream')
    check(len(x['added'])==24 and set(x['added'])==set(x['after']['files'])-set(x['before']['files']),'snapshot')
    check(not x['installed'] and not x['removed'],'registration')
    check(not any('/Applications/Windows/' in f for f in x['after']['files']),'cleanup')
    check(trace.count('PE32_APP path=')==1 and trace.count(' api=SetFileTime')==76,'calls')
    check(trace.count('WIN32_MOVE flags=0x0000000000000001')==103 and trace.count('WIN32_MOVE flags=')==103,'flags')
    pos=0
    for marker in ('api=CreateProcessA','M142_CHILD_CREATED command=0x0000000000000003 pid=0x000000000000000a','M142_CHILD_EXIT pid=0x000000000000000a code=0x0000000000000000','M142_ROOT_EXIT pid=0x0000000000000009 code=0x0000000000000000','W8_SETUP_REJECT missing executable output','M8_JOB_FAILED code=0x0000000000000002'):
        pos=trace.index(marker,pos)+len(marker)
    check('M8_JOB_DONE' not in trace[pos:] and '0000045d' not in trace.lower() and '1117' not in trace,'unexpected outcome')
replay(doc,log)
for bad in (log.replace('M142_CHILD_EXIT','missing'),log.replace('api=SetFileTime','missing'),log+'M8_JOB_DONE',log+' 1117',log+' error=0x000000000000045d'):
    try:replay(doc,bad)
    except ValueError:continue
    raise ValueError('mutation accepted')
print('Both exits zero, missing output rejected, no registration. Five mutations rejected.')

import runpy;runpy.run_path(str(d/'verify_files.py'))
