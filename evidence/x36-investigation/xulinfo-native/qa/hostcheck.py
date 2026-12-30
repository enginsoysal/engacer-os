from ctypes import *
import msvcrt,json
from pathlib import Path
w=Path(__file__).parent
k=WinDLL("kernel32",use_last_error=True)
observations=[]
with open(__file__,'rb') as f:
 h=c_void_p(msvcrt.get_osfhandle(f.fileno()))
 for info,size in [(1,24),(1,23),(1,20),(9,8),(9,7),(2,0),(2,2),(2,4),(2,5),(2,6),(2,7),(2,8),(2,11),(2,512)]:
    b=create_string_buffer(bytes([0x77])*512)
    set_last_error(0)
    code=k.GetFileInformationByHandleEx(h,info,b,size)
    status=get_last_error()
    row=[info,size,code,status,int.from_bytes(b.raw[:4],"little"),[b.raw[4:6].hex(),b.raw[10]==119,b.raw[126:128]==b'ww'] if info==2 else None,b.raw[size:size+1].hex()]
    print(row)
    observations.append(row)
from tempfile import TemporaryFile
with TemporaryFile(dir=w,buffering=0) as f:
 f.write(b'X'*12037)
 f.seek(8081)
 h=c_void_p(msvcrt.get_osfhandle(f.fileno()))
 for length,size in [(4075,7),(-1,8),(4075,8),(16509,8)]:
    eof=c_longlong(length)
    set_last_error(0)
    code=k.SetFileInformationByHandle(h,6,byref(eof),size)
    status=get_last_error()
    row=[6,length,size,code,status,f.tell()]
    print(row)
    observations.append(row)
 f.seek(0)
 assert f.read()==b'X'*4075+bytes(16509-4075)
(w/'hostcheck.json').write_text(json.dumps(observations,indent=2))

