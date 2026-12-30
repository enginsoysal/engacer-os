from ctypes import *
import msvcrt,json
from pathlib import Path
w=Path(__file__).parent
k=WinDLL("kernel32",use_last_error=True)
observations=[]
def test(name,call,pre,cap,post=()):
 b=create_unicode_buffer(4096)
 set_last_error(0)
 code=call(*pre,b,cap,*post)
 status=get_last_error()
 print(name,cap,code,status,len(b.value),repr(b.value) if name.startswith('volume') else '')
 observations.append([name,cap,code,status,len(b.value)])
 return code,b.value
q=k.QueryDosDeviceW
n,device=test('dos',q,['C:'],4096)
test('dos-short',q,['C:'],2)
test('dos-absent',q,['QA_NO_DRIVE_37'],4096)
vol=k.GetVolumePathNameW
for n in (1,2,3,4,50):
 test('volume',vol,['C:\\Users\\Owner\\Documents\\X.bin'],n)
test('volume-relative',vol,['.\\item.tmp'],64)
if not k.GetLogicalDrives() & (1<<16):test('volume-unknown',vol,['Q:\\invalid'],64)
p=k.K32GetProcessImageFileNameW
n,path=test('process',p,[c_void_p(-1)],4096)
test('process-short',p,[c_void_p(-1)],2)
test('process-invalid',p,[None],512)
with open(__file__,'rb') as f:
 h=c_void_p(msvcrt.get_osfhandle(f.fileno()))
 for mode in [0,2,4]:
    n,path=test('file-'+str(mode),k.GetFinalPathNameByHandleW,[h],4096,[mode])
    test('short-'+str(mode),k.GetFinalPathNameByHandleW,[h],2,[mode])
    test('exact-'+str(mode),k.GetFinalPathNameByHandleW,[h],n,[mode])
test('file-invalid',k.GetFinalPathNameByHandleW,[None],512,[0])
(w/'hostcheck.json').write_text(json.dumps(observations,indent=2))

