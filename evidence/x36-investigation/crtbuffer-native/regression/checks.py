from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
docs='/Users/Owner/Documents/'
seed=(w/'challenge.bin').read_bytes()
N=4097*17
payload=bytes((seed[i%128]^(i//64)^((i*71)//2048))%256 for i in range(N))
wide='\u03a9\U0001f600'.encode('utf-16le')
err=0xffffffff
expected=[1]*5+[4097,N,0,N//16,N,32,N,0,217,N-1,err,1,217,N,0,99,0,99,0,N-3,3,*payload[-3:],0,99,190,98,0,97,1,payload[97]]
expected.extend([err,22,0,22,err,22,err,22,err,98,0,0,22,0])
expected.extend([0x03a9,0xd83d,0xde00,6,0,0x03a9,2,0x4321,0,0xffff,0x4321,2,0xd83d,0xde00,6,0xffff,0xffff,0x03a3,0x03a3,6,0])
need(len(expected)==72,'complete oracle')
expected.extend([0]*56)
def compare(raw):
 actual=struct.unpack('<128I',raw)
 return [(i,e,n) for i,(e,n) in enumerate(zip(expected,actual)) if e!=n]
if __name__=='__main__':
 x=read('vri64/result/observation.json')
 raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
 print(struct.unpack('<128I',raw)[:72])
 print(compare(raw))
