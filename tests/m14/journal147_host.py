"""Original MSI plans through the production builder, byte oracle and I/O fault adapter."""
import ctypes,hashlib,json,os,struct,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'tools/build'))
from m1 import command,pinned_tools

def require(condition, detail):
    if not condition:
        raise AssertionError(detail)

def main():
 out=ROOT/'build/m14-native/stage7/journal-host';out.mkdir(parents=True,exist_ok=True);
 (out/'results.json').unlink(missing_ok=True)
 (out/'unexpected-refusal.json').unlink(missing_ok=True)
 tools=pinned_tools();objects=[]
 sources=['user/windows8/msi-journal147.c','user/windows8/msi-plan147.c','user/windows8/msi-cost147.c','user/windows8/msi_db.c','runtime/sha256.c','tests/m14/journal147_host.c']
 for source in sources:
  obj=out/(Path(source).stem+'.obj');command([tools['clang'],'--target=x86_64-pc-windows-msvc','-O2','-Wall','-Wextra','-Werror','-ffreestanding','-fno-builtin','-fno-stack-protector','-mno-stack-arg-probe','-I',ROOT/'include','-c',ROOT/source,'-o',obj]);objects.append(obj)
 dll=out/'journal.dll';command([tools['lld-link'],'/dll','/noentry','/nodefaultlib','/timestamp:0','/out:'+str(dll),*objects]);lib=ctypes.CDLL(str(dll))
 Alloc=ctypes.CFUNCTYPE(ctypes.c_void_p,ctypes.c_void_p,ctypes.c_size_t);Free=ctypes.CFUNCTYPE(None,ctypes.c_void_p,ctypes.c_void_p);Failure=ctypes.CFUNCTYPE(None,ctypes.c_char_p);Size=ctypes.CFUNCTYPE(ctypes.c_size_t,ctypes.c_void_p);live={};state=dict(bytes=0,peak=0,fail_after=-1,bad=False);checks=0
 @Alloc
 def allocate(context,n):
  if state['fail_after']==0:return None
  if state['fail_after']>0:state['fail_after']-=1
  b=ctypes.create_string_buffer(n);address=ctypes.addressof(b);live[address]=(b,n);state['bytes']+=n;state['peak']=max(state['peak'],state['bytes']);return address
 @Free
 def release(context,address):
  if address not in live:state['bad']=True;return
  state['bytes']-=live.pop(address)[1]
 @Size
 def size(address):return live[address][1]
 @Failure
 def failure(message):
  (out/'unexpected-refusal.json').write_bytes(json.dumps(dict(passed=False,error=message.decode())).encode());os._exit(87)
 lib.init147.argtypes=[Alloc,Free,Failure];lib.init147(allocate,release,failure);lib.journal_init147.argtypes=[Size];lib.journal_init147(size);lib.open147.argtypes=[ctypes.c_void_p,ctypes.c_uint];lib.cost147.argtypes=[ctypes.c_char_p];lib.set147.argtypes=[ctypes.c_char_p,ctypes.c_char_p];lib.journal_file147.argtypes=[ctypes.c_char_p,ctypes.c_uint64,ctypes.c_void_p,ctypes.c_uint];lib.journal_data147.restype=ctypes.c_void_p;lib.get147.argtypes=[ctypes.c_char_p];lib.get147.restype=ctypes.c_char_p
 packages=[ROOT/'third_party/7zip/7z2606-x64.msi',Path(os.environ['LOCALAPPDATA'])/'EngacerOS/Research/M14/0/npp.8.9.9.1.Installer.x64.msi'];samples=[]
 for package in packages:
  raw=package.read_bytes();source=ctypes.create_string_buffer(raw);lib.open147(source,len(raw));require(lib.set147(b'ALLUSERS',b'1')==0, "lib.set147(b'ALLUSERS',b'1')==0");lib.cost147(b'C:\\Users\\Owner');baseline=state['bytes']
  for fail_after in range(18):
   state['fail_after']=fail_after
   if lib.journal_create147():
    digest=ctypes.create_string_buffer(hashlib.sha256(raw).digest())
    lib.journal_file147(b'.EngacerMSI/source.msi',len(raw),digest,4);lib.journal_properties147();lib.journal_seal147();lib.journal_close147()
   require(state['bytes']==baseline and not state['bad'], "state['bytes']==baseline and not state['bad']");checks+=1
  state['fail_after']=-1;require(lib.journal_create147(), 'lib.journal_create147()');digest=ctypes.create_string_buffer(hashlib.sha256(raw).digest());require(lib.journal_file147(b'.EngacerMSI/source.msi',len(raw),digest,4)==0, "lib.journal_file147(b'.EngacerMSI/source.msi',len(raw),digest,4)==0");require(lib.journal_properties147()==0, 'lib.journal_properties147()==0');require(lib.journal_seal147()==0, 'lib.journal_seal147()==0');checks+=4
  n=lib.journal_bytes147();data=ctypes.string_at(lib.journal_data147(),n);require(n<131072, 'n<131072');require(data[40:72]==hashlib.sha256(raw).digest(), 'data[40:72]==hashlib.sha256(raw).digest()');require(data[72:104]==hashlib.sha256(data[:72]+bytes(32)+data[104:]).digest(), 'data[72:104]==hashlib.sha256(data[:72]+bytes(32)+data[104:]).digest()');checks+=3
  # Independently decode every recorded property and preserve exact case/value bytes.
  at=1024;actual={};cache=0
  while at<n:
   kind,count=struct.unpack_from('<II',data,at);require(count>=8 and count%8==0 and at+count<=n, 'count>=8 and count%8==0 and at+count<=n')
   if kind==5:
    a,b=struct.unpack_from('<II',data,at+8);name=data[at+16:at+16+a-1].decode();value=data[at+16+a:at+16+a+b-1].decode();require(name not in actual, 'name not in actual');actual[name]=value
   elif kind==1:cache+=1;require(data[at+8:at+264].split(b'\0')[0]==b'.EngacerMSI/source.msi', "data[at+8:at+264].split(b'\\0')[0]==b'.EngacerMSI/source.msi'")
   else:raise AssertionError(kind)
   at+=count;checks+=1
  require(at==n and cache==1 and actual['ProductName'] and actual['ALLUSERS']=='1' and actual['ProgramMenuFolder']==r'C:\ProgramData\Microsoft\Windows\Start Menu\Programs'+'\\', "at==n and cache==1 and actual['ProductName'] and actual['ALLUSERS']=='1' and actual['ProgramMenuFolder']==r'C:\\ProgramData\\Microsoft\\Windows\\Start Menu\\Programs'+'\\\\'");checks+=1
  for fault,wanted in [(1,5),(2,29),(3,1117),(4,1117),(5,1117),(0,0)]:require(lib.journal_write147(fault)==wanted, 'lib.journal_write147(fault)==wanted');checks+=1
  require(lib.journal_read147(0)==1 and lib.journal_read147(1)==0, 'lib.journal_read147(0)==1 and lib.journal_read147(1)==0');checks+=2
  samples.append(dict(package=package.name,source_sha256=hashlib.sha256(raw).hexdigest(),journal_bytes=n,properties=len(actual),journal_sha256=hashlib.sha256(data).hexdigest()));lib.journal_close147();require(state['bytes']==baseline, "state['bytes']==baseline");lib.close147();require(not live and state['bytes']==0 and not state['bad'], "not live and state['bytes']==0 and not state['bad']");checks+=2
  # Reopen the original source and reconstruct the exact selection atomically.
  lib.open147(source,len(raw));require(lib.journal_import_image147()==0, 'lib.journal_import_image147()==0');checks+=1
  for fail_after in range(61):
   state['fail_after']=-1;require(lib.set147(b'EngacerUserSentinel',b'keep until successful restore')==0, "lib.set147(b'EngacerUserSentinel',b'keep until successful restore')==0");baseline=state['bytes'];state['fail_after']=fail_after;status=lib.journal_restore147();state['fail_after']=-1
   if status==8:require(lib.get147(b'EngacerUserSentinel')==b'keep until successful restore' and state['bytes']==baseline, "lib.get147(b'EngacerUserSentinel')==b'keep until successful restore' and state['bytes']==baseline")
   else:require(status==0 and not lib.get147(b'EngacerUserSentinel') and lib.get147(b'ProductVersion')==actual['ProductVersion'].encode(), "status==0 and not lib.get147(b'EngacerUserSentinel') and lib.get147(b'ProductVersion')==actual['ProductVersion'].encode()")
   require(not state['bad'], "not state['bad']");checks+=3
  require(lib.journal_restore147()==0, 'lib.journal_restore147()==0');lib.cost147(b'C:\\Users\\Owner');require(lib.journal_restore147()==87, 'lib.journal_restore147()==87');checks+=2
  lib.journal_close147();lib.close147();require(not live and state['bytes']==0, "not live and state['bytes']==0");checks+=1
 # Two bundles can have the same generation. Only the recorded app owns this dependency journal.
 owner=b'{00000000-0000-0000-0000-000000000001}'
 other=b'{00000000-0000-0000-0000-000000000002}'
 lib.journal_component147.argtypes=[ctypes.c_char_p]
 lib.journal_read_target1412.argtypes=[ctypes.c_char_p]
 lib.open147(source,len(raw));lib.cost147(b'C:\\Users\\Owner')
 require(lib.journal_component147(owner)==1 and lib.journal_create147(), 'lib.journal_component147(owner)==1 and lib.journal_create147()')
 require(lib.journal_properties147()==0 and lib.journal_write147(0)==0, 'lib.journal_properties147()==0 and lib.journal_write147(0)==0')
 journal=ctypes.string_at(lib.journal_data147(),lib.journal_bytes147())
 code=journal[104:144].split(bytes(1))[0]
 require(journal[928:966]==owner, 'journal[928:966]==owner')
 base=b'/Applications/Windows/'
 require(lib.journal_read_target1412(base+owner+b'/Dependencies/'+code)==1, "lib.journal_read_target1412(base+owner+b'/Dependencies/'+code)==1")
 require(lib.journal_read_target1412(base+other+b'/Dependencies/'+code)==0, "lib.journal_read_target1412(base+other+b'/Dependencies/'+code)==0")
 require(lib.journal_read_target1412(base+code)==0, 'lib.journal_read_target1412(base+code)==0')
 lib.journal_close147();lib.close147();require(not live and not state['bad'], "not live and not state['bad']");checks+=8
 # A patch source has its own identity and digest within the app cache.
 path=b'.EngacerMSI/{00000000-0000-0000-0000-000000000003}.msp'
 patch_digest=ctypes.create_string_buffer(hashlib.sha256(b'patch bytes').digest())
 lib.open147(source,len(raw));lib.cost147(b'C:\\Users\\Owner')
 for paths, size, expected in [
  ([path], 11, 0), ([path], 0, 87), ([path], 16 * 1024 * 1024 + 1, 87),
  ([path, path], 11, 87), ([path[:-4]+b'.exe'], 11, 87),
  ([b'.EngacerMSI/source.msi'], 11, 87),
  ([b'.EngacerMSI/../foreign.msp'], 11, 87),
 ]:
  require(lib.journal_create147(), 'lib.journal_create147()')
  require(lib.journal_file147(b'.EngacerMSI/source.msi',len(raw),digest,4)==0, "lib.journal_file147(b'.EngacerMSI/source.msi',len(raw),digest,4)==0")
  for candidate in paths:
   require(lib.journal_file147(candidate,size,patch_digest,16)==0, 'lib.journal_file147(candidate,size,patch_digest,16)==0')
  require(lib.journal_seal147()==expected, 'lib.journal_seal147()==expected')
  lib.journal_close147();checks+=1
 require(lib.journal_create147(), 'lib.journal_create147()')
 require(lib.journal_file147(b'.EngacerMSI/source.msi',len(raw),digest,4)==0, "lib.journal_file147(b'.EngacerMSI/source.msi',len(raw),digest,4)==0")
 require(lib.journal_file147(b'7z.exe',574464,digest,1)==0, "lib.journal_file147(b'7z.exe',574464,digest,1)==0")
 require(lib.journal_seal147()==0, 'lib.journal_seal147()==0')
 lib.journal_prepare_patch1412.argtypes=[ctypes.c_char_p,ctypes.c_char_p,ctypes.c_void_p]
 require(lib.journal_prepare_patch1412(path,b'7z.exe',patch_digest)==0, "lib.journal_prepare_patch1412(path,b'7z.exe',patch_digest)==0")
 require(lib.journal_prepare_patch1412(path,b'neighbor.exe',patch_digest)==1168, "lib.journal_prepare_patch1412(path,b'neighbor.exe',patch_digest)==1168")
 checks+=2
 lib.journal_close147()
 for cache_name,cache_digest,mixed,expected in (
  (b'.EngacerMSI/source.msix',digest,False,0),
  (b'.EngacerMSI/source.msi',digest,False,87),
  (b'.EngacerMSI/source.msix',patch_digest,False,87),
  (b'.EngacerMSI/source.msix',digest,True,87),
 ):
  require(lib.journal_create147(), 'lib.journal_create147()')
  require(lib.journal_file147(cache_name,len(raw),cache_digest,32)==0, 'lib.journal_file147(cache_name,len(raw),cache_digest,32)==0')
  if mixed:require(lib.journal_file147(b'.EngacerMSI/source.msi',len(raw),digest,4)==0, "lib.journal_file147(b'.EngacerMSI/source.msi',len(raw),digest,4)==0")
  require(lib.journal_seal147()==expected, 'lib.journal_seal147()==expected')
  lib.journal_close147();checks+=1
 lib.close147();require(not live and not state['bad'], "not live and not state['bad']")
 report=dict(passed=True,checks=checks,scope='Production builder and original MSI properties with independent binary/SHA decoding, allocation failures, atomic selection restoration before recosting and simulated I/O faults; native durable filesystem recovery remains unqualified',packages=samples,peak_host_tracked_bytes=state['peak'],retained_host_tracked_bytes=state['bytes'],sources={p:hashlib.sha256((ROOT/p).read_bytes()).hexdigest()for p in sources+['user/windows8/msi-journal147.h','include/engine/wintxn147.h','tests/m14/journal147_host.py']});(out/'results.json').write_bytes((json.dumps(report,indent=2)+'\n').encode());print('PASS journal builder',checks)
if __name__=='__main__':main()
