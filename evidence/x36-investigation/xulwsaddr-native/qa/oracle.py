from ctypes import *
import json
from pathlib import Path
w=Path(__file__).parent
a=WinDLL("ws2_32")
a.inet_ntop.restype=c_void_p
data=create_string_buffer(768)
if a.WSAStartup(0x0202,data):raise RuntimeError('startup')
addresses=[(2,'127.39.1.219'),(2,'0.0.0.0'),(2,'255.255.255.255'),(23,'2001:0DB8:0000:0001:0000:0000:0000:ABCD'),(23,'::1'),(23,'::'),(23,'::ffff:192.0.2.201'),(23,'2001:db8:0:0:2:0:0:3'),(2,'300.2.1.4'),(2,'127.1'),(23,'2001::1::2'),(23,'12:23:1'),(55,'127.0.0.1')]
results=[]
for family,text in addresses:
 buf=create_string_buffer(16);out=create_string_buffer(64)
 a.WSASetLastError(0)
 ok=a.inet_pton(family,text.encode(),buf);err=a.WSAGetLastError()
 if ok==1:
    assert a.inet_ntop(family,buf,out,64)==addressof(out)
    tiny=create_string_buffer(64)
    assert not a.inet_ntop(family,buf,tiny,len(out.value))
    short=a.WSAGetLastError()
 else:short=None
 results.append([family,text,ok,err,buf.raw.hex(),out.value.decode(),short])
a.WSACleanup()
(w/'addresses.json').write_text(json.dumps(results,indent=2))
for r in results:print(r)

