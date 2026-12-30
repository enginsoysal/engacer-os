from pathlib import Path
import ctypes as c,hashlib
w=Path(__file__).parent
k=c.windll.kernel32
a=c.create_unicode_buffer(143)
class Pkg(c.Structure):
 _fields_=[('reserve',c.c_uint),('arch',c.c_uint),('v',c.c_ulonglong),('name',c.c_wchar_p),('publisher',c.c_wchar_p),('resources',c.c_wchar_p),('publisherid',c.c_wchar_p)]
alphabet='0123456789abcdefghjkmnpqrstvwxyz'
v=int.from_bytes(hashlib.sha256('CN=Engacer'.encode('utf-16le')).digest()[:8],'big')<<1
pub=''.join(alphabet[(v>>(5*(12-j)))&31] for j in range(13))
p=Pkg(0,9,(3<<48)+(5<<32)+(17<<16)+91,'Engacer.IndependentProbe','CN=Engacer','',pub)
n=c.c_uint(143);print(k.PackageFullNameFromId(c.byref(p),c.byref(n),a),a.value)
n.value=143;print(k.PackageFamilyNameFromId(c.byref(p),c.byref(n),a),a.value)
f=a.value;n.value=143;print(k.FormatApplicationUserModelId(f,'Desk42',c.byref(n),a),a.value)

