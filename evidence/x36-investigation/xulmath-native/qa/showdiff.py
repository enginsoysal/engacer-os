from pathlib import Path
w=Path(__file__).parent
import collections,json,struct
exec((w/'verify.py').read_text(encoding="utf-8-sig").split('gate(x,log,cpu,True)')[0])
p,bad,err=compare(validate(x,log,cpu))
print(f'Peak accepted ULP {p}. Bad values {len(bad)}',collections.Counter(d[0] for d in bad),'errno differences',len(err),collections.Counter(d[0] for d in err))
def dbl(v):return struct.unpack('<d',struct.pack('<Q',v))[0]
cases=read('cases.json')['samples']
for row in bad+err:
 name,z,u,v,*extra=row
 a,b,c,n=cases[z]
 print(name, z, dbl(a),dbl(b),dbl(c),n,'value' if extra else 'errno',hex(u),hex(v),*extra)

