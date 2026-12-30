from pathlib import Path
import json
w=Path(__file__).parent
seed=(w/'challenge.bin').read_bytes()
def pull(i,n):return [1,n,*seed[i:i+n]]
r=[1,1,*pull(0,11),11,*pull(11,13),24,43,*pull(43,7),*pull(50,16),66,0,0,6,1,1,0,6,*pull(0,8),*pull(66,6),8,0,0,6,*pull(72,12),0,0,6,-1,9,-1,9,0,17,21,0,77,0,13,0,1,1,1,0,23,*pull(13,23),0,1]
print(len(r))
out=w/'expected.json'
if out.exists():assert r==json.loads(out.read_text())
else:out.write_text(json.dumps(r))
