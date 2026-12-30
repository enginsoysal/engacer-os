from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
docs='/Users/Owner/Documents/'
seed=(w/'challenge.bin').read_bytes()
expected=[0]*352
refs=read('expected.json')
need(len(refs)==316,'Windows reference')
expected[:316]=refs
expected[316:340]=[316,1,1,1,1,1,1,1,22,1,22,1,1,1,1,258,1,258,1,0,3,1,0x261200+seed[2],1]
expected[347:349]=[1,1]
def compare(raw):
 actual=struct.unpack('<352I',raw)
 goal=expected.copy()
 need(actual[340] and actual[341] and actual[340]!=actual[341] and actual[346]==actual[341],'independent thread')
 goal[340]=actual[340]
 goal[341]=goal[346]=actual[341]
 return [(i,e,n) for i,(e,n) in enumerate(zip(goal,actual)) if e!=n]
if __name__=='__main__':
 x=read('vri64/result/observation.json')
 raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
 print(struct.unpack('<352I',raw)[316:])
 print(compare(raw))
