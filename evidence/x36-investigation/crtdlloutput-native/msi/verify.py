"""Replay a failed installation observation. This must not certify installation."""
from pathlib import Path
import json,hashlib
d=Path(__file__).parent
doc=json.loads((d/'observation.json').read_bytes())
log=(d/'guest.log').read_text('utf8',errors='replace')
def check(v,s):
    if not v: raise ValueError(s)
def replay(x,trace):
    check(x['build']=='43dc9065712851e9de84034334b3bdf6' and x['build'] in trace,'build')
    check(x['target']=='/Users/Owner/Downloads/Firefox Setup 160.0.1.msi','path')
    for snapshot in (x['before'],x['review']['disk'],x['stage']['disk'],x['after']):
        check(snapshot['msi']=='6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681','MSI')
    check(12015 in x['review']['buttons'] and 12017 in x['stage']['buttons'],'actions')
    staged=[v for k,v in x['stage']['disk']['hashes'].items() if '/InstallerStage/' in k]
    check(staged==[dict(size=95785328,sha256='a33f62ee551ff8308edee0eb4078a14e3190d6da230c735317b1f390662c1816',exactPayload=True)],'stream')
    check(len(x['added'])==99 and set(x['added'])==set(x['after']['files'])-set(x['before']['files']),'snapshot')
    check(not x['installed'] and not x['removed'],'registration')
    check(not any('/Applications/Windows/' in f for f in x['after']['files']),'cleanup')
    output=x['runtime_output']
    def reports(out,tag):return [v for v in out.splitlines() if v.startswith(tag)]
    prior=(d/'prior.json').read_bytes()
    check(hashlib.sha256(prior).hexdigest()=='12df255b752f6682b59ac909899ebdc45241ba16cf4b5267bfb028a72f2a77dc','baseline')
    old=json.loads(prior)['runtime_output']
    previous=set(reports(old,'Unsupported import: '))
    now=reports(output,'Unsupported import: ')
    split=output.index('Mapped PE image: firefox.exe ')
    check(len(previous)==20 and len(now)==44 and len(set(now))==40 and not previous.intersection(now),'imports')
    check(len(reports(output[:split],'Unsupported import: '))==20 and len(reports(output[split:],'Unsupported import: '))==24,'per process')
    check(output.count('Import diagnostics stopped')==1 and 'Import diagnostics stopped after 24 unresolved entries' in output[split:],'cutoff')
    check(len(set(reports(output,'Unavailable on call: ')))==26,'explicit refusals')
    check('Mapped PE image: mozglue.dll bytes=' in output[split:],'next library')
    for exe in ('firefox.exe','default-browser-agent.exe'):
        check('Mapped PE image: '+exe+' bytes=' in output,'children')
    check(output.count('Mapped PE image: vcruntime140_1.dll bytes=')==2,'runtime')
    check(trace.count('SHELL_COPY flags=0x0000000000000614 status=0x0000000000000000')==75,'copies')
    pos=0
    for pid,code in [('b',1),('c',1),('a',0)]:
        pos=trace.index(f'M142_CHILD_EXIT pid=0x000000000000000{pid} code=0x000000000000000{code}',pos)+1
    check('M8_JOB_FAILED code=0x0000000000000001' in trace[pos:] and 'M8_JOB_DONE' not in trace[pos:] and '0000045d' not in trace.lower() and '1117' not in trace,'outcome')
ref=json.loads((d/'expected.json').read_bytes())
rows=[json.loads(line) for line in (d/'pending.jsonl').read_bytes().splitlines()]
def compare(rows):
    observed={}
    for r in rows:
        for path,v in r['files'].items():
            folder='.pending/Drive/Program Files/Mozilla Firefox/'
            if folder not in path: continue
            key='core/'+path.split(folder,1)[1]
            if key in ref:observed[key]=(key,v['size'],v['sha256'])
    check(len(observed)==75 and set(observed.values())=={(k,v['size'],v['sha256']) for k,v in ref.items() if k.startswith('core/')},'files')
compare(rows)
replay(doc,log)
for bad in (log.replace('M142_CHILD_EXIT','missing'),log.replace('SHELL_COPY','missing'),log+'M8_JOB_DONE',log+' 1117',log+' error=0x000000000000045d'):
    try:replay(doc,bad)
    except ValueError:continue
    raise ValueError('mutation accepted')
for k in ('size','sha256'):
    bad=json.loads(json.dumps(rows))
    for r in bad:
        for path,v in r['files'].items():
            if path.endswith('/firefox.exe'):v[k]=0
    try:compare(bad)
    except ValueError:continue
    raise ValueError('bad file accepted')
for item in ('Unsupported import: ','Unavailable on call: ','Mapped PE image: vcruntime140_1.dll'):
    try:replay(dict(doc,runtime_output=doc['runtime_output'].replace(item,'missing')),log)
    except ValueError:continue
    raise ValueError('bad diagnostic accepted')
try:replay(dict(doc,runtime_output=doc['runtime_output']+'Import diagnostics stopped'),log)
except ValueError:pass
else:raise ValueError('extra cutoff accepted')
print('75 provisional files. Installer children failed. Eleven controls rejected. 40 distinct new reports, second process truncated at 24, 26 on-call refusals.')
import runpy;runpy.run_path(str(d/'verify_files.py'))
