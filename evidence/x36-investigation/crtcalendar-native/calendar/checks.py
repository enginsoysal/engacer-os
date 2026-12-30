from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
docs='/Users/Owner/Documents/'
refs=read('expected.json')
need(len(refs)==28,'Windows rows')
v=read('cases.json')
h=(w/'cases.h').read_text()
need(h.count('"'+v['fmt']+'"')==2 and all('{'+','.join(map(str,d))+'}' in h for d in v['dates']),'same inputs')
expected=[1,1,1,0]+[len(s) for s in refs[4:]]+[0,34,1,42,0,34,1,43,0,22,1,0,22,1,4,1,4,1]+[0]*18
def compare(raw):
 need(len(raw)==256+28*384,'length')
 actual=struct.unpack('<64I',raw[:256])
 delta=[(i,e,n) for i,(e,n) in enumerate(zip(expected,actual)) if e!=n]
 for i,e in enumerate(refs):
    text=raw[256+384*i:256+384*(i+1)]
    if text!=e.encode('utf-16le').ljust(384,b'\0'):
        delta.append((64+i,e,text.decode('utf-16le','replace').rstrip('\0')))
 return delta
if __name__=='__main__':
 x=read('vri64/result/observation.json')
 raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
 for i,e,n in compare(raw):
    print(i,str(e)[66:] if i>=64 else e,str(n)[66:] if i>=64 else n)

