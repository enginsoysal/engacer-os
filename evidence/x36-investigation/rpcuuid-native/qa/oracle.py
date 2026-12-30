from pathlib import Path
w=Path(__file__).parent
import ctypes as C,json,uuid
seed=(w/'challenge.bin').read_bytes()
rp=C.WinDLL('rpcrt4')
ids=[bytes(16),b'\xff'*16]+[seed[i:i+16] for i in range(0,128,16)]
texts=[str(uuid.UUID(bytes_le=x)).upper() for x in ids]+[None,'','{}','{00000000-0000-0000-0000-000000000000}','00112233-4455-6677-8899-aabbccddeefg','00112233-4455-6677-8899-aabbccddeeff0','00112233445566778899aabbccddeeff','q'*36,'00112233-4455-6677-8899-aabbccddee']
actual={}
P=C.c_void_p
for k in 'AW':
 t,f,free=[getattr(rp,n+k) for n in ('UuidToString','UuidFromString','RpcStringFree')]
 t.argtypes=[P,C.POINTER(P)];f.argtypes=[C.c_char_p if k=='A' else C.c_wchar_p,P];free.argtypes=[C.POINTER(P)]
 for value in ids:
    p=P()
    assert t(value,C.byref(p))==0 and p.value
    got=C.string_at(p).decode() if k=='A' else C.wstring_at(p)
    assert got==str(uuid.UUID(bytes_le=value))
    assert free(C.byref(p))==0 and p.value is None
 for idx,v in enumerate(texts):
    data=(C.c_ubyte*16)(*([165]*16))
    rc=f(v.encode() if k=='A' and v is not None else v,data)
    result=[rc,bytes(data).hex() if rc==0 else None]
    assert rc==(0 if idx<=10 else 1705)
    assert result==actual.setdefault(str(idx),result)
h='static const B ids[][16]={'+','.join('{'+','.join(map(str,x))+'}' for x in ids)+'};\n'
for k in ('A','W'):
 h+='static const '+('char' if k=='A' else 'W')+'* text'+k+'[]={'+','.join(('L' if k=='W' else '')+json.dumps(v) if v is not None else '0' for v in texts)+'};\n'
out=[actual,[str(uuid.UUID(bytes_le=x)) for x in ids]]
p=w/'expected.json';q=w/'cases.h'
if p.exists():assert out==json.loads(p.read_bytes()) and q.read_text()==h
else:p.write_text(json.dumps(out,indent=2));q.write_text(h)
print('Host passed',len(texts),len(ids))

