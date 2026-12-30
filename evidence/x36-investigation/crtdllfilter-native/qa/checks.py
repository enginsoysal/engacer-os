from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
docs='/Users/Owner/Documents/'
expected=[n%2**32 for n in read('expected.json')]
need(len(expected)==96,'96 fields')
need(bytes(map(int,(w/'seed.h').read_text().split(',')))==(w/'challenge.bin').read_bytes(),'seed')
for i,(sig,subtype) in enumerate([(11,0),(4,0),(8,131),(8,129)]):
 need(expected[i*24:i*24+24]==[0]*10+[0xffffffff,1,sig,subtype,0,1,1,0,0xffffffff,0xffffffff,1,1,0,0],'host handler sequence')
def compare(raw):
 actual=struct.unpack('<96I',raw)
 return [(i,e,n) for i,(e,n) in enumerate(zip(expected,actual)) if e!=n]
if __name__=='__main__':
 x=read('vri64/result/observation.json')
 raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
 print(compare(raw))
