from pathlib import Path
import ctypes as c,json,struct
w=Path(__file__).parent
a=c.CDLL('ucrtbase')
a.setlocale.restype=c.c_char_p
assert a.setlocale(0,b'C')==b'C'
a._errno.restype=c.POINTER(c.c_int)
ep=a._errno()
results=[]
for i,x in enumerate(json.loads((w/'cases.json').read_bytes())):
 row=[]
 for name,t in [('strtod',c.c_double),('strtof',c.c_float),('wcstod',c.c_double),('wcstof',c.c_float)]:
    wide=name.startswith('w')
    buf=c.create_unicode_buffer(x) if wide else c.create_string_buffer(x.encode('ascii'))
    f=getattr(a,name);f.restype=t;f.argtypes=[c.c_void_p,c.POINTER(c.c_void_p)]
    end=c.c_void_p()
    ep[0]=0
    rc=f(buf,c.byref(end));err=ep[0]
    off=end.value-c.addressof(buf)
    assert not wide or off%2==0
    bits=struct.unpack('<Q',struct.pack('<d',rc))[0] if t==c.c_double else struct.unpack('<I',struct.pack('<f',rc))[0]
    row.extend([bits,off//(2 if wide else 1),err])
 assert row[:6]==row[6:]
 results.append(row)
p=w/'expected.json'
if p.exists():assert results==json.loads(p.read_bytes())
else:p.write_text(json.dumps(results,indent=2))
print('100 rows, Windows UCRT C locale')
