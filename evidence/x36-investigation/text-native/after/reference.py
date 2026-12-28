from pathlib import Path
import ctypes as c,json,platform,struct,hashlib
w=Path(__file__).parent
rows=json.loads((w/'vectors.json').read_bytes())
k=c.WinDLL('kernel32',use_last_error=True)
actual=[]
for x in rows:
    kind=x['kind']
    result=c.create_string_buffer(bytes(i^0xb7 for i in range(80)),80)
    src=c.create_string_buffer(bytes.fromhex(x['data']),128)
    inp=None if x['opt']&8 else c.byref(src)
    dst=None if x['opt']&4 or not x['capacity'] else c.byref(result,4)
    subst=c.c_int(0x5c563213)
    c.set_last_error(0)
    if kind==0:r=k.MultiByteToWideChar(x['cp'],x['flags'],inp,x['n'],dst,x['capacity'])
    elif kind==1:r=k.WideCharToMultiByte(x['cp'],x['flags'],inp,x['n'],dst,x['capacity'],b'!' if x['opt']&2 else None,c.byref(subst) if x['opt']&1 else None)
    elif kind in (2,3):
        fn=k.lstrcpyW if kind==2 else k.lstrcatW
        fn.restype=c.c_void_p
        if kind==3:
            raw=src.raw[:64].decode('utf-16le').split('\0')[0].encode('utf-16le')+b'\0\0'
            c.memmove(c.byref(result,4),raw,len(raw))
        r=int(fn(c.byref(result,4),c.byref(src,0 if kind==2 else 64))==c.addressof(result)+4)
    elif kind==4:r=k.lstrcmpW(inp,c.byref(src,64))
    elif kind==5:r=k.CompareFileTime(inp,c.byref(src,8))
    actual.append([r,c.get_last_error(),subst.value,result.raw.hex()])
(w/'reference.json').write_text(json.dumps(dict(system=platform.version(),bits=8*c.sizeof(c.c_void_p),input_sha=hashlib.sha256((w/'challenge.bin').read_bytes()).hexdigest(),values=actual),indent=2))
for x,y in zip(rows,actual):
    if 'permissive-mb' in x['name'] or x['name'].startswith('null-') or 'invalid-' in x['name'] or 'substitute' in x['name'] or x['kind']==4:print(x['name'],*y[:3])

