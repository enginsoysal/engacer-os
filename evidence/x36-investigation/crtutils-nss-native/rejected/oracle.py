from pathlib import Path
w=Path(__file__).parent
import json,ctypes as c,struct
u=c.CDLL('ucrtbase');P,I,U,H,S=c.c_void_p,c.c_int,c.c_uint,c.c_size_t,c.c_char_p
def fn(n,ret,*args):
 f=getattr(u,n);f.argtypes=args;f.restype=ret;return f
assert fn('setlocale',S,I,S)(0,b'C')==b'C'
r=[0]*1152
for i in range(-1,256):r[(i+1)*3:(i+2)*3]=[getattr(u,k)(i)&0xffffffff for k in ('isalpha','isalnum','toupper')]
b=c.create_string_buffer(b'WWWWX\0'+b'W'*58,64);p=c.addressof(b)+4
r[788]=int(fn('strcat',P,P,S)(p,b'abc123')==p)
append=fn('strncat',P,P,S,H)
r[789]=int(append(p,b'wxyzh',3)==p);r[790]=int(append(p,b'other',0)==p)
find=fn('strpbrk',P,P,S);r[791]=find(p,b'y2')-p;r[792]=int(not find(p,b'JK'))
span=fn('strspn',H,P,S);r[793]=span(p,b'Xbca21');r[794]=span(p,b'')
r[772:788]=struct.unpack('<16I',b.raw)
nums=["0","123","-1"," +42q","4294967295","4294967296","-4294967296","0xFFFFFFFF!", "0x100000000", "0x","-0x", "0000789","0000789","Z9!", "-","", "   -00123a", "+10102","1fEr","10000000000000000000000000","-0","4294967294w"]
bases=[0,10,10,10,10,10,10,0,16,16,0,8,10,36,0,10,10,2,16,10,10,10]
parse=fn('strtoul',U,P,c.POINTER(P),I);ep=fn('_errno',c.POINTER(I))()
for i,(n,base) in enumerate(zip(nums,bases)):
 b=c.create_string_buffer(n.encode());end=P();ep[0]=0
 v=parse(b,c.byref(end),base);r[800+i*3:803+i*3]=[v,end.value-c.addressof(b),ep[0]]
seed=(w/'challenge.bin').read_bytes()
a=[(seed[i]*256+i,seed[127-i]*256+i) for i in range(96)]
expected=sorted(a,reverse=True)
rows=(U*192)(*(n for p in a for n in p))
PP=c.POINTER(U);CB=c.CFUNCTYPE(I,PP,PP);calls=[]
@CB
def cmp(p,q):
 calls.append(0)
 return (q[0]>p[0])-(q[0]<p[0])
fn('qsort',None,P,H,H,CB)(rows,96,8,cmp)
assert list(rows)==[n for p in expected for n in p]
r[870]=int(bool(calls));r[880:1072]=list(rows)
calls.clear()
key=U(a[73][0]);search=fn('bsearch',P,P,P,H,H,CB)
hit=search(c.byref(key),rows,96,8,cmp);assert hit
r[871]=int(bool(calls));r[872]=c.cast(hit,PP)[1];r[873]=(hit-c.addressof(rows))//8
calls.clear();key.value=0x10000
r[874]=int(not search(c.byref(key),rows,96,8,cmp));r[875]=int(bool(calls))
out=w/'expected.json'
if not out.exists():out.write_text(json.dumps(r))
else:assert r==json.loads(out.read_bytes())
print(len(r),'Windows C locale results and guards',r[198:201],r[870:876])
