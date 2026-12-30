from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
refs=read('expected.json')
docs='/Users/Owner/Documents/'
seed=(w/'challenge.bin').read_bytes()
expected=[0]*1280
text=refs['values']+sum(refs['wide'],[])
need(len(text)==1095,'complete oracle')
expected[:1095]=text
expected[1099]=1095
def checksum(data):
 result=0
 for n in data:result=(result*31+n)&0xffffffff
 return result
expected[1100:1107]=[1,65,937,55357,56898,122,0]
expected[1108:1114]=[1,1,checksum(seed[i%128]^(i>>6) for i in range(5177)),1,checksum(seed[(i+7)%128]^(i>>7) for i in range(3097)),1]
expected[1114:1123]=[0,1,1,9007,0,53,1,0,53]
expected[1123:1132]=[12,19,12,0,1,1,1,31,31]
expected[1134:1140]=[1,0,1,0x261200+seed[6],1,619]
expected[1143:1147]=[1,1,717,0]
def compare(raw):
 actual=struct.unpack('<1280I',raw)
 goal=expected.copy()
 need(actual[1132]!=actual[1133] and actual[1132] and actual[1133]==actual[1142] and actual[1142],'separate thread id and callback')
 goal[1132]=actual[1132]
 goal[1133]=goal[1142]=actual[1133]
 return [(i,e,n) for i,(e,n) in enumerate(zip(goal,actual)) if e!=n]
if __name__=='__main__':
 x=read('vri64/result/observation.json')
 raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
 print(struct.unpack('<1280I',raw)[1100:1147])
 print(compare(raw))

