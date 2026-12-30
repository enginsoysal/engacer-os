from pathlib import Path
import struct,json,re,hashlib,sys,subprocess
w=Path(__file__).parent
native,dbg=map(Path,sys.argv[1:3])
b=native.read_bytes();debug=dbg.read_bytes()
N=subprocess.check_output(['llvm-nm','-S',dbg]).decode()
def ptr(blob,addr):
 for i in range(struct.unpack_from('<H',blob,56)[0]):
    k,flags,off,start,phys,n,mem,align=struct.unpack_from('<II6Q',blob,struct.unpack_from('<Q',blob,32)[0]+i*56)
    if k==1 and start<=addr<start+n:return off+addr-start
 raise ValueError(hex(addr))
def string(addr):
 if not addr:return ''
 i=ptr(b,addr)
 return b[i:b.index(b'\0',i)].decode()
def tab(name,fmt):
 x=re.search('^([0-9a-f]+) ([0-9a-f]+) r '+name+'$',N,re.M)
 pos,size=[int(k,16) for k in x.groups()]
 data=b[ptr(b,pos):ptr(b,pos)+size]
 assert data==debug[ptr(debug,pos):ptr(debug,pos)+size]
 return struct.iter_unpack(fmt,data)
providers=[string(v).lower() for v, in tab('provider_names145','<Q')]
exports={(id,string(sym)) for sym,address,id in tab('api8_table','<QQI4x') if address}
guards={(id,string(sym) if sym else '#'+str(ord)) for id,ord,sym,address in tab('guards144','<IIQQ') if address}
refuse={x for x, in tab('target_refusals145','<Q')}
def key(pid,name):
 ord=name.startswith('#')
 msg=bytes([pid,0,int(ord)])+(struct.pack('<H',int(name[1:])) if ord else name.encode())
 v=14695981039346656037
 for n in msg:v=((v^n)*1099511628211)&0xffffffffffffffff
 return v
print('table',len(exports),len(guards),len(refuse),providers)
maps={'kernelbase.dll':'kernel32.dll','combase.dll':'ole32.dll','api-ms-win-core-winrt-l1-1-0.dll':'ole32.dll','api-ms-win-core-winrt-string-l1-1-0.dll':'ole32.dll'}
ref=json.loads((w/'reference.json').read_bytes())['items']
files={n.split('/')[-1].lower() for n in ref}
rows=json.loads((w/'imports.json').read_bytes())
data={}
for file,row in rows.items():
 if row['machine']!='x86_64':continue
 data[file]={}
 for orig,names in row['imports'].items():
    layer,dll=orig.split()
    dest=maps.get(dll,dll)
    if dll.startswith('api-ms-win-crt') and dll.encode()+b'\0' in b:dest='ucrtbase.dll'
    pid=providers.index(dest) if dest in providers else None
    status={}
    for sym in names:
        if (pid,sym) in exports:tag='registered'
        elif (pid,sym) in guards or pid and key(pid,sym) in refuse:tag='explicit-guard'
        elif pid is None and dll in files:tag='package-dependency'
        elif not sym.startswith('#') and sym.encode()+b'\0' not in b:tag='name-absent-from-runtime'
        else:tag='other-resolution-not-excluded'
        status.setdefault(tag,[]).append(sym)
    data[file][orig]={'provider':pid,'status':status}
    if file=='core/vcruntime140.dll' and layer=='Import':print(orig,pid,{k:len(v) for k,v in status.items()},(status.get('name-absent-from-runtime') or [''])[0])
report=dict(byName={sym:sorted(providers[p] for p,name in exports if name==sym) for sym in sorted({s for row in rows.values() for ary in row['imports'].values() for s in ary}) if any(s==sym for p,s in exports)},runtime=hashlib.sha256(b).hexdigest(),providers=providers,table=len(exports),data=data)
p=w/'registered.json'
if p.exists():assert report==json.loads(p.read_bytes())
else:p.write_text(json.dumps(report,indent=2))





