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
 actual=struct.unpack('<4608I',raw)
 want,table=read('expected.json')
 need(len(want)==actual[511]==327 and len(table)==26,'expected values')
 need(0<=actual[512]<4096 and not any(actual[327:511]) and not any(actual[513+actual[512]:]),'padding')
 guest={k>>16:k&65535 for k in actual[513:513+actual[512]]}
 need(len(guest)==actual[512] and all(i!=j for i,j in guest.items()),'valid pairs')
 diff=[(i,e,g) for i,(e,g) in enumerate(zip(want,actual)) if e!=g]
 case=[(i,table.get(str(i),i),guest.get(i,i)) for i in sorted(set(map(int,table))|set(guest)) if table.get(str(i),i)!=guest.get(i,i)]
 return diff,case
if __name__=='__main__':
 delta,case=compare(read('vri64/result/observation.json'))
 print(delta,len(case),case[:4],case[-4:])
