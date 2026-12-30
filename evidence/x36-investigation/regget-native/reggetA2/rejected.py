from verify import *
d=validate(x,log,cpu)
need([i for i,g,e in d]==[14,16],'wrong failure')
for i,g,e in d:
 need(g[:3]==[0,1,16] and e[:3]==[0,1,34] and g[3][:40]==e[3][:40] and g[3][40:]=='ac'*36 and e[3][40:]!='ac'*36,'expected short expansion')
print('Rejected 2 shortened expanded strings returning 16 instead of 34 bytes.')
