from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
docs='/Users/Owner/Documents/'
seed=(w/'challenge.bin').read_bytes()
payload=seed+bytes([10,26,255,seed[7]])
expected=[0]*128
err=0xffffffff
expected[:20]=[1,0,1,1,1,1,34,err,2,1,1,0,1,1,13,128,10,26,255,0]
expected[20:30]=[1,258,1,258,1,0,3,1,0x261200+seed[2],1]
expected[32:45]=[0,1,1,1,1,13,seed[0],0,128,10,26,255,seed[7]]
expected[46:65]=[seed[7],err,0,1,22,0,err,2,77,0,0,1,13,0,0,err,2,err,22]
def compare(raw):
 actual=struct.unpack('<128I',raw)
 goal=expected.copy()
 need(actual[30] and actual[31] and actual[30]!=actual[31] and actual[45]==actual[31],'independent thread')
 goal[30]=actual[30]
 goal[31]=goal[45]=actual[31]
 return [(i,e,n) for i,(e,n) in enumerate(zip(goal,actual)) if e!=n]
if __name__=='__main__':
 x=read('vri64/result/observation.json')
 raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
 print(struct.unpack('<128I',raw)[:65])
 print(compare(raw))
