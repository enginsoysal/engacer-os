import itertools,json,re,struct,sys,hashlib
from pathlib import Path
assert __debug__
out=Path(sys.argv[1])
pin=json.loads((out/'pin.json').read_text())
n=pin['count']
log=(out/'serial.log').read_text(errors='replace')
children=[int(v,16) for v in re.findall(r'M142_CHILD_CREATED command=\S+ pid=(0x\w+)',log)]
def words(name):
 b=(out/name).read_bytes()
 return list(struct.unpack('<%dI'%(len(b)//4),b))
data=words('l0')
print(children,data)
assert 'M45_AHCI_CONTROLLER_QUARANTINED' not in log and 'code=0x000000000000045d' not in log
assert 'M7_DESKTOP_READY build='+pin['pin']['build'] in log
assert len(children)==len(set(children))==n+1
events=[dict(re.findall(r'(\w+)=(\S+)',line)) for line in log.splitlines() if line.startswith('W8_RESOURCES event=')]
created=[e for e in events if e['event']=='created']
assert [int(e['slots'],16) for e in created]==list(range(1,n+2))+[n+1]
assert created[-1]['slot']==created[3]['slot']
assert all(e['event']=='created' for e in events[:n+1])
assert events[n+1]['event']=='exit' and int(events[n+1]['pid'],16)==children[2]
codes={int(p,16):int(c,16) for p,c in re.findall(r'M142_CHILD_EXIT pid=(0x\w+) code=(0x\w+)',log)}
assert codes=={p:77 if i==2 else i+10 for i,p in enumerate(children)},codes
def consume(k):
 result=data[:k]
 del data[:k]
 assert len(result)==k
 return result
parent=consume(1)[0]
assert parent not in children and 'M142_ROOT_EXIT pid=0x%016x code=0x0000000000000000'%parent in log
tids=set()
def identity(i):
 p,t,q,u=consume(4)
 assert p==q==children[i] and t==u and t and t not in tids
 tids.add(t)
for i in range(n):identity(i)
def calc(a):
 return [s&0xffffffff for s in itertools.accumulate(a)]
for i in range(n+1):
 a=words('i%d'%i)
 assert len(a)==4096
 pair=[children[i],sum(a)&0xffffffff]
 assert words('r%d'%i)==pair
 if i<n:assert consume(2)==pair
 if i==2:
  assert not (out/'o2').exists()
 else:
  b=words('o%d'%i)
  assert b==calc(a)
  a[203]^=1
  assert b!=calc(a)
assert words('g0')==[0x12345678]
def finish(i):
 row=consume(9)
 assert row==[0,1,77 if i==2 else 10+i,1,1,0,6,4294967295,6],row
assert consume(3*n)==[258,1,259]*n
def inventory(expected):
 k=len(expected)
 assert consume(2)==[1,k*4]
 assert set(consume(k))==expected
 rows=[consume(2) for _ in expected]
 assert {pid for pid,ppid in rows}==expected
 assert all(ppid==parent for pid,ppid in rows if pid!=parent)
 assert consume(2)==[18,1]
live={parent,*children[:-1]}
inventory(live)
if n in [3,6]:
 assert consume(6)==[0,8,0,0,0,0]
 assert log.count('reason=process_slots_full')==1
finish(2)
inventory(live-{children[2]})
assert consume(3*(n-1))==[258,1,259]*(n-1)
identity(n)
finish(n)
for i in range(n):
 if i!=2:finish(i)
inventory({parent})
assert not data
result=dict(parent=parent,children=children,worker_count=n,terminated=children[2],reuse=children[-1],outputs=n,quarantine=False,mutated_inputs_rejected=n,judge=hashlib.sha256(Path(__file__).read_bytes()).hexdigest())
(out/'verdict.json').write_text(json.dumps(result,indent=2))
print(result)
