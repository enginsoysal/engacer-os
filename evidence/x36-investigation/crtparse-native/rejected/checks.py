from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
docs='/Users/Owner/Documents/'
expected=sum(read('expected.json'),[])
need(len(expected)==1200,'expected 1200 fields')
v=read('cases.json')
need(len(v)==100 and ',\n'.join(json.dumps(t).replace(r'\u000b',r'\v') for t in v) in (w/'cases.h').read_text(),'same inputs as Windows')
def compare(raw):
 actual=struct.unpack('<1200Q',raw)
 return [(i,e,n) for i,(e,n) in enumerate(zip(expected,actual)) if e!=n]
if __name__=='__main__':
 x=read('vri64/result/observation.json')
 raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
 for i,e,n in compare(raw):
    print(i,i//12,v[i//12][:20],i%12,hex(e),hex(n))

