from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
docs='/Users/Owner/Documents/'
seed=(w/'challenge.bin').read_bytes()
payload=b'A'+bytes(97+k%26 for k in seed[:13])+b'BCD'
err=0xffffffff
hw='rdrand=on' in (w/'control.py').read_text(encoding='utf-8-sig')
expected=([1,22,22,16,0,1] if hw else [0,22,22,0,16,0])+[1,0,0,0,1,1,1,13,3,13,0,1,1,2,14,0,1,9,9]
expected.extend([0,0,65,1,7,7,1,0,3,5,5,8,0,err,22,err,22,0,0,1,1,1,0,0,0,1,65,11,0,22,22])
need(len(expected)==56,'complete oracle')
expected.extend([0]*72)
def compare(raw):
 actual=struct.unpack('<128I',raw)
 return [(i,e,n) for i,(e,n) in enumerate(zip(expected,actual)) if e!=n]
if __name__=='__main__':
 x=read('vri64/result/observation.json')
 print(x.get('buffer'))
 raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
 print(struct.unpack('<128I',raw)[:56])
 print(compare(raw))
