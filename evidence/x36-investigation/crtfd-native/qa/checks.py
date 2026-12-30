from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
docs='/Users/Owner/Documents/'
def records(x):
 for file in ('report.bin',*('fd%d.bin'%i for i in range(4))):
    path=docs+file
    need(path not in x['before']['files'],'prior result')
    obj=x['run']['disk']['hashes'][path]
    raw=bytes.fromhex(obj['hex'])
    need(obj['sha256']==sha(raw) and obj==x['boot1-end']['hashes'][path],'report byte integrity')
    yield raw
def compare(x):
 raw,*files=records(x)
 actual=list(struct.unpack('<80I',raw))
 data=bytearray((w/'challenge.bin').read_bytes())
 data[:4]=bytes([10,0,13,10]);data[-1]=10
 expected=[0,16384,0,16384,1,22,22,22,22,0,16384,4294967295,9,0,0,0]
 for i in range(4):
    expected.extend([0,0,32768 if i%2 else 16384,1,0,4294967295,22,0,3,125,0,4294967295,9,0,0,0])
 diff=[(i,e,g) for i,(e,g) in enumerate(zip(expected,actual)) if e!=g]
 for i,file in enumerate(files):
    want=data.replace(bytes([10]),bytes([13,10])) if i in (0,3) else data
    if want!=file:diff.append((i,len(want),len(file)))
 return diff
if __name__=='__main__':print(compare(read('vri64/result/observation.json')))
