from pathlib import Path
import copy,struct,json,re,hashlib,math
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
docs='/Users/Owner/Documents/'
expected=read('expected.json')
need(len(expected)==554,'554 Windows fields')
cases=read('cases.json')
need(','.join('{'+hex(x)+'ULL,'+str(n)+'}' for x,n in cases) in (w/'cases.h').read_text(),'same inputs')
def d(n):return struct.unpack('<d',struct.pack('<Q',n))[0]
def close(i,e,n):
 if i<512 and i%8==6:
    a=d(cases[i//8][0])
    if a>0 and math.isfinite(a) and math.isfinite(d(n)):return abs(e-n)<=1
 return e==n
def compare(raw):
 actual=struct.unpack('<554Q',raw)
 return [(i,e,n) for i,(e,n) in enumerate(zip(expected,actual)) if not close(i,e,n)]
if __name__=='__main__':
 x=read('vri64/result/observation.json')
 raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
 print('tolerated',[(i,abs(n-e)) for i,(e,n) in enumerate(zip(expected,struct.unpack('<554Q',raw))) if e!=n and close(i,e,n)])
 for i,e,n in compare(raw):
    print(i,cases[i//8] if i<512 else 'handler',hex(e),hex(n))

