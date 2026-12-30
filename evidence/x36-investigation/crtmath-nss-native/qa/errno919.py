from oracle import u,case,ep,fp,D
f=u.exp;f.argtypes=[D];f.restype=D
for j in [16,18,20,31,60]:
 x=fp(case['a'][j]);ep[0]=919;y=f(x)
 print(x,y,ep[0])
 assert y==0 and ep[0]==919
