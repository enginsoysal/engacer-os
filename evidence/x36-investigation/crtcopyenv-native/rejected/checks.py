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
 actual=struct.unpack('<384I',raw)
 seed=(w/'challenge.bin').read_bytes()
 want=sum(read('expected.json'),[])+[82,1]+[65+c%26 for c in seed[:82]]+[1]*12+[22]+[0]*7
 need(len(want)==384,'expected values')
 return [(i,e,g) for i,(e,g) in enumerate(zip(want,actual)) if e!=g]
if __name__=='__main__':print(compare(read('vri64/result/observation.json')))
