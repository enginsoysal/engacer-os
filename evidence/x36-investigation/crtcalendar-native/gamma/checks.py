from pathlib import Path
import copy,struct,json,re,hashlib,math
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
docs='/Users/Owner/Documents/'
expected=read('expected.json')
need(len(expected)==288,'expected 288 rows')
v=read('cases.json')
need([int(n,16) for n in re.findall('0x([a-f0-9]+)U',(w/'cases.h').read_text())]==v,'Windows and guest inputs')
def same(x,y,t):
 if math.isnan(y):return math.isnan(x)
 if not math.isfinite(y):return x==y
 return math.isfinite(x) and abs(x-y)<=t*max(1,abs(y))
def tol(i):return 2e-6 if i%3==1 else 1e-12
def fvalue(i,u):
 return struct.unpack('<f' if i%3==1 else '<d',u.to_bytes(4 if i%3==1 else 8,'little'))[0]
wins=[]
for i,row in enumerate(expected):
 x=float.fromhex(row['input'])
 orig=struct.unpack('<d',struct.pack('<Q',v[i//3]))[0]
 if i%3==1:orig=struct.unpack('<f',struct.pack('<f',orig))[0]
 need(orig.hex()==row['input'],'input origin')
 pole=math.isfinite(x) and x<=0 and x.is_integer()
 need(row['pole']==pole and row['errno']==34*int(pole),'errno reference')
 ref=float.fromhex(row['math'])
 if not same(float.fromhex(row['win']),ref,tol(i)):wins.append(i)
def compare(raw):
 actual=struct.unpack('<576Q',raw)
 delta=[]
 for i,row in enumerate(expected):
    u,e=actual[2*i:2*i+2]
    need(i%3!=1 or u<2**32,'float width')
    rc=fvalue(i,u)
    if not same(rc,float.fromhex(row['math']),tol(i)) or e!=row['errno']:delta.append((i,row['input'],row['math'],rc.hex(),e))
 return delta
if __name__=='__main__':
 print('Windows outliers',wins)
 for i in [i for i in wins if i%3==0][:5]:print(i,expected[i])
 x=read('vri64/result/observation.json')
 raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
 print(compare(raw))
for i in wins:
 row=expected[i]
 x=float.fromhex(row['input'])
 n=1-math.floor(x)
 need(x<0 and 1<n<=2048,'unexpected Windows outlier range')
 alt=math.lgamma(x+n)-math.fsum(math.log(abs(x+k)) for k in range(n))
 need(same(alt,float.fromhex(row['math']),1e-12),'positive-argument recurrence')
