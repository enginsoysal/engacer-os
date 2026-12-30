from pathlib import Path
import random,json,ctypes,struct
w=Path(__file__).parent
rng=random.Random(9201648)
f=ctypes.WinDLL('kernel32').CompareStringOrdinal
f.argtypes=[ctypes.c_void_p,ctypes.c_int,ctypes.c_void_p,ctypes.c_int,ctypes.c_int]
f.restype=ctypes.c_int
rows=[];cases=[]
def units(x):
 if type(x)==list:return x
 b=x.encode('utf-16le',errors='surrogatepass')
 return list(struct.unpack('<%dH'%(len(b)//2),b))
def pair(a,b,m=None,n=None):
 a,b=units(a),units(b)
 m=len(a) if m is None else m
 n=len(b) if n is None else n
 assert max(len(a),len(b))<9
 aa=(ctypes.c_ushort*9)(*a);bb=(ctypes.c_ushort*9)(*b)
 results=[f(aa,m,bb,n,i) for i in [0,1]]
 assert min(results)>0
 rows.append([a,m,b,n]+results)
 cases.append('{%d,%d,{%s},{%s}},'%(m,n,','.join(map(str,list(aa))),','.join(map(str,list(bb)))))
for a,b in [('',''),('','a'),('A',''),('a','ABC'),('XY','xy'),('Q\x00x','q\x00a'),('Ab','Abc'),('Z','['),('é','É'),('Ä','Ä'),('ä','Ö'),('ø','Ø'),('œ','Œ'),('İ','i'),('ı','I'),('ß','ẞ'),('ſ','S'),('Ξ','ξ'),('ς','Σ'),('σ','Σ'),('ё','Ё'),('Д','д'),('𐐀','𐐨'),('💜','💚'),('a😀','a😀'),('a\u0301','á'),('K','K')]:
 pair(a,b);pair(a,b,-1,-1);pair(a,b,len(units(a)),-1)
pair('abc','abz',2,2)
for v in range(65536):
 c=chr(v)
 if len(c.upper())==1 and c!=c.upper():pair(c,c.upper())
for i in range(2048):
 a=[rng.randrange(65536) for j in range(4)]
 b=a[:i%4]+[rng.randrange(65536) for j in range(4-i%4)]
 pair(a,b)
(w/'cases.h').write_text('\n'.join(cases)+'\n')
(w/'expected.json').write_text(json.dumps(rows,indent=None))
print(len(rows),rows[:2])

