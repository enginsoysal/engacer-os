"""Independent comparison against the original build artifact. Only metadata leaves this folder."""
from pathlib import Path
import struct,hashlib,sys,json,subprocess,re
w=Path(__file__).parent
p=Path(sys.argv[1])
b=p.read_bytes()
def sha(d):return hashlib.sha256(d).hexdigest()
def fnv(d):
 h=2166136261
 for v in d:h=((h^v)*16777619)&0xffffffff
 return h
def u(off):return struct.unpack_from('<I',b,off)[0]
def h(off):return struct.unpack_from('<H',b,off)[0]
pe=u(60);op=pe+24
assert b[:2]==b'MZ' and b[pe:pe+4]==b'PE\0\0' and h(pe+4)==0x8664 and h(op)==523 and h(pe+22)&0x2000
header=u(op+60)
sections=[]
for i in range(h(pe+6)):
 off=op+h(pe+20)+40*i
 name=b[off:off+8].rstrip(b'\0').decode()
 size,rva,rs,rp=struct.unpack_from('<4I',b,off+8)
 flags=u(off+36)
 assert not flags&0x20000000 or not flags&0x80000000
 sections.append(dict(name=name,rva=rva,size=size,raw=rp,raw_size=rs,flags=flags))
def raw(rva):
 section=next(s for s in sections if s['rva']<=rva<s['rva']+s['raw_size'])
 return rva+section['raw']-section['rva']
ep=raw(u(op+112))
base,nf,nn,eat,names,ords=struct.unpack_from('<6I',b,ep+16)
exports=[]
for i in range(nn):
 start=raw(u(raw(names)+i*4));key=b[start:b.index(0,start)].decode()
 ordinal=h(raw(ords)+i*2)
 assert ordinal<nf
 rva=u(raw(eat)+ordinal*4)
 exports.append(dict(name=key,ordinal=base+ordinal,rva=rva))
details=subprocess.check_output(['llvm-readobj','--coff-exports',p],text=True)
assert all(('Name: '+e['name']+'\n') in details for e in exports)
elf=Path(sys.argv[2]).read_bytes()
assert b in elf
text=next(s for s in sections if s['name']=='.text')
assert text['size']<=text['raw_size']
d=dict(text_sha=sha(b[text['raw']:text['raw']+text['size']]),header_sha=sha(b[:header]),sha=sha(b),runtime=sha(elf),length=len(b),header_bytes=header,header_fnv=fnv(b[:header]),image_size=u(op+56),sections=sections,exports=exports,ordinal_base=base,function_count=nf)
out=w/(p.stem+'-mapped.json')
if out.exists():assert d==json.loads(out.read_bytes())
else:out.write_text(json.dumps(d,indent=2))
print('Original build DLL verified inside runtime',len(sections),len(exports))
