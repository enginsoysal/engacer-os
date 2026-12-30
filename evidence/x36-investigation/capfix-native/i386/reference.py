from pathlib import Path
import ctypes as c,struct,json,hashlib
def oracle(path):
 api=c.windll.version
 w=str(path)
 n=api.GetFileVersionInfoSizeW(w,None)
 assert n
 buf=c.create_string_buffer(n)
 assert api.GetFileVersionInfoW(w,0,n,buf)
 def get(k,t=1):
    ptr=c.c_void_p()
    length=c.c_uint()
    assert api.VerQueryValueW(buf,k,c.byref(ptr),c.byref(length))
    return c.string_at(ptr.value,t*length.value).hex()
 out=dict(windows_capacity=n,root=get('\\'),translation=get('\\VarFileInfo\\Translation'),version=get('\\StringFileInfo\\040904b0\\FileVersion',2),product=get('\\StringFileInfo\\040904b0\\ProductName',2))
 b=path.read_bytes()
 i=b.index('VS_VERSION_INFO\0'.encode('utf-16le'))-6
 length=struct.unpack_from('<H',b,i)[0]
 out.update(raw=length,raw_hex=b[i:i+length].hex(),resource_sha256=hashlib.sha256(b[i:i+length]).hexdigest(),sha256=hashlib.sha256(b).hexdigest())
 return out

