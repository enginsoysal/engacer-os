"""Verify the independently published QA record and the worker it exercised."""
import hashlib,sys,subprocess,re,json
from pathlib import Path
w=Path(__file__).resolve().parent
q=w/'qa'
def digest(path): return hashlib.sha256(path.read_bytes()).hexdigest()
def require(value,error):
    if not value: raise ValueError(error)
def healthy(log):
    return not re.search(rb'\b1117\b|\b0x0*45d\b|ERROR_IO_DEVICE|M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN',log,re.I)
for mutation in (b'M8_JOB_FAILED code=0x000000000000045d',b'Error: 1117',b'ERROR_IO_DEVICE'):
    require(not healthy(mutation),'missed test fault')
listed=set()
for line in (q/'SHA256SUMS').read_text().splitlines():
    sha,name=line.split('  ',1)
    f=(q/name).resolve()
    require(f.is_relative_to(q) and f not in listed and digest(f)==sha,name)
    listed.add(f)
require(listed=={p for p in q.rglob('*') if p.is_file() and p.name!='SHA256SUMS'},'incomplete inventory')
worker=json.loads((q/'worker.json').read_bytes())
require(set(worker['sources'])=={'reader.c','build.py','access.inc'},'source inventory')
for name,sha in worker['sources'].items():
    require(digest(w/name)==sha,name)
logs=sorted(q.rglob('*.log'))
require(len(logs)>=4,'missing guest logs')
for log in logs:
    require(healthy(log.read_bytes()),str(log))
subprocess.run([sys.executable,'-B',q/'verify.py'],check=True)
print('Verified',len(listed),'QA files and',len(logs),'logs. Worker',worker['sha256'])
