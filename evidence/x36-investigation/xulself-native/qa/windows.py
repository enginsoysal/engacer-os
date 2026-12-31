from ctypes import *
k=WinDLL("kernel32",use_last_error=True)
k.VirtualAlloc.argtypes=[c_void_p,c_size_t,c_uint,c_uint]
k.VirtualAlloc.restype=c_void_p
k.VirtualQueryEx.argtypes=[c_void_p,c_void_p,c_void_p,c_size_t]
k.VirtualQueryEx.restype=c_size_t
k.VirtualProtectEx.argtypes=[c_void_p,c_void_p,c_size_t,c_uint,POINTER(c_uint)]
k.VirtualFree.argtypes=[c_void_p,c_size_t,c_uint]
me=c_void_p(-1)
b=k.VirtualAlloc(None,12288,0x3000,4)
assert b
def measure(i):
 r=(c_ulonglong*6)()
 assert k.VirtualQueryEx(me,b+i,r,48)==48
 print(i,r[0]-b,r[1]-b,r[3],r[4]>>32)
old=c_uint()
try:
 measure(0);measure(5011)
 assert k.VirtualProtectEx(me,b+4096,4096,2,byref(old))
 measure(4095);measure(4096);measure(8192);measure(8191)
 assert k.VirtualProtectEx(me,b+4096,4096,4,byref(old))
 measure(0);measure(12287)
finally:assert k.VirtualFree(b,0,0x8000)
