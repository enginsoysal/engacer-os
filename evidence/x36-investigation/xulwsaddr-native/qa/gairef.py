from ctypes import *
import json
from pathlib import Path
w=Path(__file__).parent
a=WinDLL("ws2_32")
data=create_string_buffer(768)
if a.WSAStartup(0x0202,data):raise RuntimeError('startup')
class Info(Structure):pass
Info._fields_=[('flags',c_int),('family',c_int),('stype',c_int),('proto',c_int),('size',c_size_t),('canon',c_char_p),('addr',c_void_p),('next',POINTER(Info))]
cases=[("127.20.30.40","31042",4,2,1,6),("127.0.0.1","http",4,2,1,6),("localhost","https",0,2,1,6),("127.0.0.1","53",4,2,2,17),("127.0.0.1","http",12,2,1,6),("not-a-number","443",4,2,1,6),("127.0.0.1","99999",4,2,1,6),("127.0.0.1","nosuchlocalserviceqa",4,2,1,6),("127.0.0.1","80",4,55,1,6),("127.0.0.1","80",4,2,95,6),(None,"75",1,2,1,6),(None,"76",0,2,1,6)]
results=[]
for host,port,flags,family,stype,proto in cases:
 p=POINTER(Info)()
 hint=Info(flags,family,stype,proto)
 a.WSASetLastError(0)
 code=a.getaddrinfo(host.encode() if host else None,port.encode(),byref(hint),byref(p))
 r=[code,a.WSAGetLastError(),int(bool(p))]
 if p:
    x=p.contents
    r.extend([x.family,x.stype,x.proto,x.size,string_at(x.addr,8).hex()])
    a.freeaddrinfo(p)
 else:r.extend([0,0,0,0,'00'*8])
 results.append(r)
a.WSACleanup()
(w/'resolve.json').write_text(json.dumps([cases,results],indent=2))
for r in results:print(r)

