from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
docs='/Users/Owner/Documents/'
def record(x,file):
    path=docs+file
    need(path not in x['before']['files'],'prior result')
    obj=x['run']['disk']['hashes'].get(path)
    need(obj and 'hex' in obj,'missing '+path)
    raw=bytes.fromhex(obj['hex'])
    need(obj['sha256']==sha(raw) and obj==x['boot1-end']['hashes'][path],'report byte integrity')
    return list(struct.unpack('<128I',raw))
