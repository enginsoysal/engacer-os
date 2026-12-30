from pathlib import Path
w=Path(__file__).parent
import collections,json
exec((w/'verify.py').read_text(encoding="utf-8-sig").split('gate(x,log,cpu,True)')[0])
bad=compare(validate(x,log,cpu))
print(f'Bad values {len(bad)}',collections.Counter(d[0] for d in bad))
for row in bad:
 name,j,k,v,r=row
 print(name,j,k,hex(v),hex(r))

