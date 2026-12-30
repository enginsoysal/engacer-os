from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
refs=read('expected.json')
docs='/Users/Owner/Documents/'
expected=[0]*1024
kinds=list(map(int,(w/'cases.inc').read_text().split(',')))
need(len(kinds)==len(set(kinds))==47,'kind coverage')
for i,k in enumerate(kinds):
 b=bytes.fromhex(refs['kinds'][str(k)])
 n=len(b)
 expected[i*18:(i+1)*18]=[0,122,n,0,122,n,0,1,0,n,*struct.unpack('<8I',b.ljust(32,b'\xa5'))]
for i,e in [(850,87),(852,87),(854,50),(856,87),(858,0),(860,0),(862,0),(864,1344),(882,1306),(884,0),(886,0),(888,0),(890,0),(898,1337),(902,1338),(906,0),(908,122),(911,122),(915,0),(934,0),(936,6),(938,6)]:
 expected[i:i+2]=[int(not e),e]
expected[866:882]=struct.unpack('<16I',bytes.fromhex(refs['acl']))
expected[892:897]=[int.from_bytes(bytes.fromhex(refs['descriptor']),'little'),1,1,1,1]
expected[900:902]=[1,13]
expected[904]=1
expected[910]=expected[913]=expected[917]=44
expected[918]=1
owner=bytes.fromhex('010500000000000515000000')+hashlib.sha256(b'/Users/Owner').digest()[:16]
expected[919:933]=struct.unpack('<14I',bytes(8)+owner+b'\xa5'*20)
def compare(raw):
 actual=struct.unpack('<1024I',raw)
 return [(i,'SID kind '+str(kinds[i//18]) if i<846 else 'struct',e,n) for i,(e,n) in enumerate(zip(expected,actual)) if e!=n]
if __name__=='__main__':
 x=read('vri64/result/observation.json')
 print(compare(bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])))

