"""Compare actual SID serialization with Windows; no vendor application execution."""
import ctypes as c,hashlib,json,subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
def main():
 out=ROOT/'build/m14-native/stage8/sid-host';out.mkdir(parents=True,exist_ok=True);binary=out/'sid148.dll'
 subprocess.run(['clang','-shared','-O2','-Wall','-Wextra','-Werror','-I',str(ROOT/'include'),str(ROOT/'tests/m14/sid148_host.c'),'-o',str(binary)],check=True,cwd=ROOT)
 own=c.CDLL(str(binary));win=c.WinDLL('advapi32',use_last_error=True)
 own.sid148.argtypes=[c.c_void_p,c.c_ubyte,c.c_void_p,c.POINTER(c.c_void_p)];own.release148.argtypes=[c.c_void_p]
 own.size148.argtypes=own.valid148.argtypes=[c.c_void_p];own.size148.restype=c.c_uint;own.equal148.argtypes=[c.c_void_p,c.c_void_p]
 win.AllocateAndInitializeSid.argtypes=[c.c_void_p,c.c_ubyte]+[c.c_uint]*8+[c.POINTER(c.c_void_p)];win.FreeSid.argtypes=[c.c_void_p];win.FreeSid.restype=c.c_void_p
 for actual,expected,types in [
  (own.authority148,win.GetSidIdentifierAuthority,[c.c_void_p]),
  (own.count148,win.GetSidSubAuthorityCount,[c.c_void_p]),
  (own.part148,win.GetSidSubAuthority,[c.c_void_p,c.c_uint]),
 ]:
  actual.argtypes=expected.argtypes=types
  actual.restype=expected.restype=c.c_void_p
 own.copy148.argtypes=win.CopySid.argtypes=[c.c_uint,c.c_void_p,c.c_void_p]
 own.format148.argtypes=win.ConvertSidToStringSidW.argtypes=[c.c_void_p,c.POINTER(c.c_void_p)]
 local_free=c.WinDLL('kernel32').LocalFree
 local_free.argtypes=[c.c_void_p];local_free.restype=c.c_void_p
 differences=[];checks=0
 for authority in [(0,0,0,0,0,5),(0,0,0,0,0,1),(1,2,3,4,5,6)]:
  a=(c.c_ubyte*6)(*authority);values=(c.c_uint*8)(32,544,0xffffffff,0,1,0x11223344,9,10)
  for count in range(10):
   left=c.c_void_p();right=c.c_void_p();x=bool(own.sid148(a,count,values,c.byref(left)));y=bool(win.AllocateAndInitializeSid(a,count,*values,c.byref(right)));checks+=1
   try:
    if x!=y:differences.append(dict(count=count,actual=x,expected=y))
    elif x:
     size=8+count*4;assert own.valid148(left) and own.size148(left)==size and own.equal148(left,left)
     if c.string_at(left,size)!=c.string_at(right,size):differences.append(dict(count=count,actual=c.string_at(left,size).hex(),expected=c.string_at(right,size).hex()))
     assert c.string_at(own.authority148(left),6)==c.string_at(win.GetSidIdentifierAuthority(right),6)
     assert c.string_at(own.count148(left),1)==c.string_at(win.GetSidSubAuthorityCount(right),1)
     for i in range(count):
      assert c.string_at(own.part148(left,i),4)==c.string_at(win.GetSidSubAuthority(right,i),4)
     left_copy=c.create_string_buffer(size)
     right_copy=c.create_string_buffer(size)
     assert not own.copy148(size-1,left_copy,left) and not win.CopySid(size-1,right_copy,right)
     assert own.copy148(size,left_copy,left) and win.CopySid(size,right_copy,right)
     assert left_copy.raw==right_copy.raw
     own_text=c.c_void_p();win_text=c.c_void_p()
     try:
      assert own.format148(left,c.byref(own_text))
      assert win.ConvertSidToStringSidW(right,c.byref(win_text))
      actual=c.wstring_at(own_text);expected=c.wstring_at(win_text)
      assert actual==expected,(actual,expected)
     finally:
      if own_text:own.release148(own_text)
      if win_text:local_free(win_text)
   finally:
    if left:own.release148(left)
    if right:win.FreeSid(right)
 own.parse148.argtypes=win.ConvertStringSidToSidW.argtypes=[c.c_wchar_p,c.POINTER(c.c_void_p)]
 for value in ('S-1-5-32-545','S-1-1-0','S-1-5-4294967295','S-1-5'+'-1'*15,
               'S-1-5-','invalid'):
  left=c.c_void_p();right=c.c_void_p();checks+=1
  try:
   actual=bool(own.parse148(value,c.byref(left)))
   expected=bool(win.ConvertStringSidToSidW(value,c.byref(right)))
   if actual!=expected or (actual and not own.equal148(left,right)):
    differences.append(dict(value=value,actual=actual,expected=expected))
  finally:
   if left:own.release148(left)
   if right:local_free(right)
 oversized=c.c_void_p()
 assert not own.parse148('S-1-5'+'-1'*16,c.byref(oversized)) and not oversized
 report=dict(passed=not differences,scope=__doc__,checks=checks,differences=differences,oversized_sid_rejected=True,sources={p:hashlib.sha256((ROOT/p).read_bytes()).hexdigest()for p in ['user/windows8/sid148.inc','tests/m14/sid148_host.c','tests/m14/sid148_host.py']})
 (out/'results.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8');print(json.dumps(report,indent=2));assert not differences
if __name__=='__main__':main()
