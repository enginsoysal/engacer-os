from pathlib import Path
w=Path(__file__).parent
import json,re,hashlib
slots=json.loads((w/'slots.json').read_bytes())
def need(c,msg):
 if not c:raise ValueError(msg)
def audit(t,s):
 lines=[a for a in t.splitlines() if 'PE_IMPORT36' in a]
 need(lines,'no rows')
 loaded=set(re.findall(r'Mapped PE image: (\S+) bytes=',s))|{'firefox.exe'}
 table={}
 for raw in lines:
    m=re.fullmatch(r'PE_IMPORT36 pid=(0x\w+) size=(0x\w+) descriptor=(0x\w+) slot=(0x\w+) (missing|deferred)',raw)
    need(m,'syntax')
    pid,size,desc,slot=[int(i,16) for i in m.groups()[:4]]
    need(pid==8,'PID')
    candidates=[f for f,obj in slots.items() if obj['size']==size and f.lower() in [k.lower() for k in loaded]]
    need(len(candidates)==1,repr((size,candidates,loaded)))
    name=candidates[0]
    descriptors=slots[name]['imports']
    need(desc<len(descriptors) and slot<len(descriptors[desc][1]),'bounds')
    dll,syms=descriptors[desc]
    c=table.setdefault(name,[])
    need(not c or c[-1][:2]<[desc,slot],'order or duplicate')
    c.append([desc,slot,m[5],dll+'!'+syms[slot]])
 return table
if __name__=='__main__':
 root=w/'vri64/result'
 t=(root/'boot1.log').read_text()
 s=json.loads((root/'observation.json').read_bytes())['run']['worker']
 print([k for k in s.splitlines() if k.startswith('Import totals')])
 table=audit(t,s)
 for name,c in table.items():print(name,len(c),sum(r[2]=='missing' for r in c),c[0],c[-1])
 p=w/'matched.json'
 if p.exists():need(table==json.loads(p.read_bytes()),'replay')
 else:p.write_text(json.dumps(table,indent=2))

