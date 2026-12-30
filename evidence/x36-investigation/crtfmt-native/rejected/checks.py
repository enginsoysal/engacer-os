from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
docs='/Users/Owner/Documents/'
def records(x):
 for file in ('report.bin','restart.bin'):
    path=docs+file
    need(path not in x['before']['files'],'prior result')
    obj=x['run']['disk']['hashes'][path]
    raw=bytes.fromhex(obj['hex'])
    need(obj['sha256']==sha(raw) and obj==x['boot1-end']['hashes'][path],'report byte integrity')
    yield raw
rows,payload=read('expected.json')
need(len(rows)==51 and len(payload)==738,'Windows corpus')
def compare(x):
 raw,stream=records(x)
 need(len(raw)==216*51,'reports size')
 diff=[]
 for i,(rc,err,h) in enumerate(rows):
    want=struct.pack('<ii',rc,err)+bytes.fromhex(h)
    got=raw[216*i:216*i+216]
    if want!=got:diff.append((i,[(j,e,g) for j,(e,g) in enumerate(zip(want,got)) if e!=g]))
 if stream.hex()!=payload:diff.append(('file',len(stream)))
 return diff
if __name__=='__main__':print(compare(read('vri64/result/observation.json')))
