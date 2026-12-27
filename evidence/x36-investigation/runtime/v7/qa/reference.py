"""Host Windows reference using only the Windows API with fixed text data."""
import ctypes as c,json,sys
if not __debug__ or sys.platform!='win32':raise RuntimeError('Run without -O on Windows')
convert=c.WinDLL("kernel32",use_last_error=True).WideCharToMultiByte
convert.argtypes=[c.c_uint,c.c_uint,c.c_void_p,c.c_int,c.c_void_p,c.c_int,c.c_char_p,c.POINTER(c.c_int)]
convert.restype=c.c_int
def case(data,capacity,cp=65001,flags=0,count=-1):
    units=(c.c_uint16*len(data))(*data)
    dst=c.create_string_buffer(b'%'*(capacity+2))
    used=c.c_int()
    c.set_last_error(0)
    size=convert(cp,flags,units,count,c.byref(dst,1) if capacity else None,capacity,
                 b'!' if cp==1252 else None,c.byref(used) if cp==1252 else None)
    err=c.get_last_error() if not size else None
    assert dst.raw[:1]==dst.raw[capacity+1:capacity+2]==b'%'
    return dict(count=size,error=err,usedDefault=used.value if cp==1252 else None,
                output=dst.raw[1:size+1].hex() if capacity and size else None)
data=[0x41,0xe9,0x20ac,0xd83d,0xde80,0x21,0]
tests={str(n):case(data,n) for n in (0,11,12)}
tests['legacy']=case([0x20ac,0xe9,0x4e2d,0],4,1252,0x400,4)
for flags in (0,0x80):tests['malformed_flags_'+str(flags)]=case([0xd800,0x41,0],8,65001,flags,2)
for flags in (0,0x80):tests['malformed_size_flags_'+str(flags)]=case([0xd800,0x41,0],0,65001,flags,2)
print(json.dumps(tests,indent=2))

