from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
docs='/Users/Owner/Documents/'
def records(x):
 for file in ('report.bin','full.bin','fast.bin'):
    path=docs+file
    need(path not in x['before']['files'],'prior result')
    obj=x['run']['disk']['hashes'][path]
    raw=bytes.fromhex(obj['hex'])
    need(obj['sha256']==sha(raw) and obj==x['boot1-end']['hashes'][path],'report byte integrity')
    yield list(struct.unpack('<24I' if file=='report.bin' else '<I',raw))
if __name__=='__main__':
 for r in records(read('vri64/result/observation.json')):print(r)
