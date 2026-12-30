from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
docs='/Users/Owner/Documents/'
def records(x):
 for file in ('report.bin','restart.bin','wide\u03a9.bin'):
    path=docs+file
    need(path not in x['before']['files'],'prior result')
    obj=x['run']['disk']['hashes'][path]
    raw=bytes.fromhex(obj['hex'])
    need(obj['sha256']==sha(raw) and obj==x['boot1-end']['hashes'][path],'report byte integrity')
    yield raw
def compare(x):
 raw,second,first=records(x)
 actual=struct.unpack('<128I',raw)
 seed=(w/'challenge.bin').read_bytes()
 data=bytes([65+seed[0]%26])+b'ello\nA\0B\nxyz'
 need(first==data and second==seed,'file contents')
 need(not any(p.lower().endswith(('/missingxyz.bin','/otherqa/test.bin')) for p in x['boot1-end']['files']),'failed path mutation')
 want=[1,1,1,13,0,1,9,1,1,1,128,1,1,128,0,1,2,1,9,1,2,1,13,1,9]+[0]*7
 for piece in [data[:3],data[3:6],data[6:10],data[10:],b'']:
    buf=bytearray([103]*12)
    if piece:buf[1:2+len(piece)]=piece+b'\0'
    want.extend([int(bool(piece)),*buf])
 want.extend([0]*(128-len(want)))
 return [(i,e,g) for i,(e,g) in enumerate(zip(want,actual)) if e!=g]
if __name__=='__main__':print(compare(read('vri64/result/observation.json')))
