from pathlib import Path
import ctypes as c,hashlib,os
p=Path(os.environ['WINDIR'])/'System32/cmd.exe'
s=p.read_bytes()
k='FileVersion'.encode('utf-16le')
assert s.count(k)==1
off=(s.index(k)+len(k)+5)&~3
raw=s[off:off+512].decode('utf-16le',errors='replace').split('\0')[0]
print(p.name,hashlib.sha256(s).hexdigest())
print('embedded',off,raw)
u=c.c_uint;v=c.c_void_p
a=c.CDLL(str(Path('build/m14-native/stage7/version-host/version.dll').resolve()))
a.source147.argtypes=[v,u];a.info147.argtypes=[u,v];a.query147.argtypes=[v,c.c_wchar_p,v,v]
a.source147(s,len(s))
block=c.create_string_buffer(65536)
assert a.info147(len(block),block)
key=r'\StringFileInfo\040904b0\FileVersion'
def query(fn,data):
 ptr=v();n=u()
 assert fn(data,key,c.byref(ptr),c.byref(n))
 return c.wstring_at(ptr,n.value).rstrip('\0')
actual=query(a.query147,block)
print('Engacer',actual)
assert raw==actual
b=c.WinDLL('version')
b.VerQueryValueW.argtypes=[v,c.c_wchar_p,v,v]
b.GetFileVersionInfoExW.argtypes=[u,c.c_wchar_p,u,u,v]
for flags in (1,2,3):
 ref=c.create_string_buffer(131072)
 if b.GetFileVersionInfoExW(flags,str(p),0,len(ref),ref):
  print('Windows GetFileVersionInfoExW',flags,query(b.VerQueryValueW,ref))
