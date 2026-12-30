from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
docs='/Users/Owner/Documents/'
expected=[n%2**32 for n in read('expected.json')]
need(len(expected)==670,'670 Windows fields')
need(bytes(map(int,(w/'seed.h').read_text().split(',')))==(w/'challenge.bin').read_bytes(),'seed')
def compare(raw):
 actual=struct.unpack('<670I',raw)
 return [(i,e,n) for i,(e,n) in enumerate(zip(expected,actual)) if e!=n]
if __name__=='__main__':
 x=read('vri64/result/observation.json')
 raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
 print(compare(raw))
