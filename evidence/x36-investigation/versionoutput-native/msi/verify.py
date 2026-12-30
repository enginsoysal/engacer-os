"""Replay a failed installation observation. This must not certify installation."""
from pathlib import Path
import json,hashlib,gzip
d=Path(__file__).parent
doc=json.loads((d/'observation.json').read_bytes())
log=gzip.decompress((d/"guest.log.gz").read_bytes()).decode("utf8")
def check(v,s):
    if not v: raise ValueError(s)
def replay(x,trace):
    check(x['build']=='f3a49aa8e5e2c5a0eee4993fc4647633' and x['build'] in trace,'build')
    check(x['target']=='/Users/Owner/Downloads/Firefox Setup 160.0.1.msi','path')
    for snapshot in (x['before'],x['review']['disk'],x['stage']['disk'],x['after']):
        check(snapshot['msi']=='6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681','MSI')
    check(12015 in x['review']['buttons'] and 12017 in x['stage']['buttons'],'actions')
    staged=[v for k,v in x['stage']['disk']['hashes'].items() if '/InstallerStage/' in k]
    check(staged==[dict(size=95785328,sha256='a33f62ee551ff8308edee0eb4078a14e3190d6da230c735317b1f390662c1816',exactPayload=True)],'stream')
    check(len(x['added'])==69 and set(x['added'])==set(x['after']['files'])-set(x['before']['files']),'snapshot')
    check(len(x['installed'])==45 and not x['removed'],'registration view')
    check(any(k.endswith('/product.bin') for k in x['added']),'marker')
    check(trace.count(' api=SetFileTime')==76,'extraction trace')
    pos=0
    for marker in ('api=CreateProcessA','M142_CHILD_CREATED command=0x0000000000000003 pid=0x000000000000000a','/System.dll base=','symbol=SetHandleCount','symbol=HttpQueryInfoW','M142_CHILD_EXIT pid=0x000000000000000a code=0x0000000000000000','M142_ROOT_EXIT pid=0x0000000000000009 code=0x0000000000000000','M8_JOB_DONE code=0x0000000000000000'):
        pos=trace.index(marker,pos)+len(marker)
    check(all(k not in trace for k in ['M8_PROCESS_FAULT','name=VERSION.dll error=','0000045d','1117']),'unexpected trace')
    data=(d/'install.log').read_bytes()
    [(key,info)]=[(k,v) for k,v in x['after']['hashes'].items() if k.endswith('/install.log')]
    check(info['sha256']==hashlib.sha256(data).hexdigest() and info['size']==len(data),'log digest')
    root=key.rsplit('/',1)[0]+'/'
    names=[line.strip().split('Installed File: ',1)[1] for line in data.decode('utf-16le').splitlines() if line.strip().startswith('Installed File: ')]
    check(len(names)==75 and len(set(names))==75,'claimed output')
    observed={k.lower() for k in x['after']['files']}
    check(not any((root+v.split('Mozilla Firefox\\',1)[1].replace('\\','/')).lower() in observed for v in names),'unexpected delivered file')
    check(not any(k.endswith(('/firefox.exe','/xul.dll')) for k in observed),'application unexpectedly present')
replay(doc,log)
for bad in (log.replace('M142_CHILD_EXIT','missing'),log.replace('api=SetFileTime','missing'),log.replace('M8_JOB_DONE','missing'),log+' 1117',log+' error=0x000000000000045d',log+'M8_PROCESS_FAULT',log+'name=VERSION.dll error=',log.replace('symbol=SetHandleCount','missing')):
    try:replay(doc,bad)
    except ValueError:continue
    raise ValueError('mutation accepted')
print('Rejected product marker and zero exit as installation proof: 0/75 claimed files at destination. Eight mutations rejected.')
import runpy;runpy.run_path(str(d/'verify_files.py'))
