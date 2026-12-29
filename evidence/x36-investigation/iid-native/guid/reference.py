from pathlib import Path
import ctypes as c,json,uuid,sys
w=Path(__file__).parent
native=c.WinDLL('ole32.dll').IIDFromString
native.argtypes=[c.c_wchar_p,c.c_void_p]
native.restype=c.c_uint32
challenge=(w/'challenge.bin').read_bytes()
data=[]
for stage in range(2):
    texts=[]
    for i in range(8):
        text='{'+str(uuid.UUID(bytes=challenge[16*i:16*i+16]))+'}'
        texts.append(''.join(v.upper() if (k+stage)%2 else v for k,v in enumerate(text)))
    t=texts[0]
    texts.extend([None,'',t[1:-1],t[:-1],t+'a',t[:2]+'z'+t[3:],t[:9]+'_'+t[10:],t[:16]+'é'+t[17:]])
    rows=[]
    for arg in texts:
        block=(c.c_ubyte*24)(*([0x6a]*24))
        hr=native(arg,c.byref(block,4))
        b=bytes(block)
        assert b[:4]==b[-4:]==b'\x6a'*4
        rows.append(dict(input=arg,hr=hr,output=b[4:20].hex() if hr==0 else None))
    data.append(rows)
print([hex(d["hr"]) for d in data[0]])
out=w/'windows.json'
if out.exists():
    if json.loads(out.read_bytes())['calls']!=data:raise ValueError('Windows differs')
else:out.write_text(json.dumps(dict(os=list(sys.getwindowsversion()[:3]),pointer_bits=8*c.sizeof(c.c_void_p),calls=data),indent=2)+'\n')

