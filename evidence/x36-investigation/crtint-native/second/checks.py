from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
docs='/Users/Owner/Documents/'
expected=[n%2**64 for n in read('expected.json')]
need(len(expected)==1136,'1136 Windows fields')
cases,buf=read('cases.json')
h=(w/'cases.h').read_text()
need(',\n'.join('{'+json.dumps(t).replace(r'\u000b',r'\v')+','+str(rad)+'}' for t,rad in cases) in h,'conversion inputs')
need(','.join('{'+','.join(map(str,v))+'}' for v in buf) in h,'buffer inputs')
def compare(raw):
 actual=struct.unpack('<1136Q',raw)
 return [(i,e,n) for i,(e,n) in enumerate(zip(expected,actual)) if e!=n]
if __name__=='__main__':
 x=read('vri64/result/observation.json')
 raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
 for i,e,n in compare(raw):
    print(i,cases[i//8] if i<512 else buf[(i-512)//39],hex(e),hex(n))

