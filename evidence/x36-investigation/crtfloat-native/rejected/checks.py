from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
docs='/Users/Owner/Documents/'
expected=[n%2**64 for row in read('expected.json') for n in row]
need(len(expected)==300,'expected 300 fields')
v=read('cases.json')
need([int(n,16) for n in re.findall('0x([a-f0-9]+)U',(w/'cases.h').read_text())]==v['d']+v['f']+sum(v['p'],[]),'Windows and guest inputs')
def compare(raw):
 actual=struct.unpack('<300Q',raw)
 return [(i,e,n) for i,(e,n) in enumerate(zip(expected,actual)) if e!=n]
if __name__=='__main__':
 x=read('vri64/result/observation.json')
 raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
 for i,e,n in compare(raw):
    print(i,(i-140)//4 if i>=140 else 'class'+str(i//7),hex(e),hex(n))

