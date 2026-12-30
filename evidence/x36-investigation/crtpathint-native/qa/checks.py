from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
docs='/Users/Owner/Documents/'
def records(x):
 for file in ('report.bin',):
    path=docs+file
    need(path not in x['before']['files'],'prior result')
    obj=x['run']['disk']['hashes'][path]
    raw=bytes.fromhex(obj['hex'])
    need(obj['sha256']==sha(raw) and obj==x['boot1-end']['hashes'][path],'report byte integrity')
    yield raw
def compare(x):
 raw,=records(x)
 actual=struct.unpack('<256I',raw)
 want=read('expected.json')
 need(len(want)==180,'Windows cases')
 want.extend([1,0])
 for err in [0]*5+[34,22]+[0]*4:want.extend([err,1,1,1])
 want.extend([0,0]+[0]*24+[180,228,0,0])
 need(len(want)==256,'report layout')
 need(docs+'Path36' not in x['boot1-end']['files'],'scratch directory remained')
 return [(i,e,g) for i,(e,g) in enumerate(zip(want,actual)) if e!=g]
if __name__=='__main__':print(compare(read('vri64/result/observation.json')))
