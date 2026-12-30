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
    return list(struct.unpack('<128I' if file=='report.bin' else '<20I',raw))
if __name__=='__main__':
 x=read('vri64/result/observation.json')
 parent=record(x,'report.bin')
 for i in range(8):
    a=parent[16*i:16*i+16]
    print(i,a)
    if a[1] and docs+'d%d.bin'%(a[2]%10) in x['run']['disk']['hashes']:print('child',record(x,'d%d.bin'%(a[2]%10)))
