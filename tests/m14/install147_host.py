"""Original MSI/CAB staging, immutable ownership, and extent promotion on actual V6."""
import ctypes as c,hashlib,importlib.util,json,os,re,struct,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];sys.path[:0]=[str(ROOT/'tools/build'),str(ROOT/'tests/m6')]
from m1 import command,pinned_tools
from bearssl import DEFINES, RSA_VERIFY_SOURCES
spec=importlib.util.spec_from_file_location('files147_disk',ROOT/'tests/m11/volume_host.py');storage=importlib.util.module_from_spec(spec);spec.loader.exec_module(storage);Volume=storage.Volume

def main():
 if not __debug__:raise RuntimeError("Run with assertions enabled")
 out=ROOT/'build/m14-native/stage7/install-host'
 out.mkdir(parents=True,exist_ok=True)
 (out/'results.json').unlink(missing_ok=True)
 tools=pinned_tools();objects=[]
 sources=['user/windows8/msi-actions147.c','user/windows8/msi-remove147.c','user/windows8/msi-install147.c','user/windows8/msi-registry147.c','user/windows8/msi-files147.c','user/windows8/msi-shortcuts147.c','user/windows8/msi-journal147.c','user/windows8/msi-plan147.c','user/windows8/msi-cost147.c','user/windows8/msi_db.c','user/windows8/cab147.c','user/windows8/appx-archive1412.c','third_party/libmspack/lzxd.c','third_party/miniz/miniz_tinfl.c','runtime/sha256.c','kernel/storage/volume6.c','tests/m14/files147_host.c',*RSA_VERIFY_SOURCES]
 for source in sources:
  obj=out/(Path(source).stem+'.obj');command([tools['clang'],'--target=x86_64-pc-windows-msvc','-O2','-Wall','-Wextra','-Werror','-ffreestanding','-fno-builtin','-fno-stack-protector','-mno-stack-arg-probe','-DENGINE_M7','-DENGINE_M8','-DENGINE_M11','-DENGINE_M14','-DMSPACK_NO_DEFAULT_SYSTEM','-DSIZEOF_OFF_T=8','-DDEBUG=0','-I',ROOT/'include','-I',ROOT/'third_party/bearssl-port','-I',ROOT/'third_party/bearssl/inc','-I',ROOT/'third_party/bearssl/src',*[f'-D{k}={v}' for k,v in DEFINES.items()],'-I',ROOT/'third_party/libmspack-port','-I',ROOT/'third_party/libmspack','-I',ROOT/'third_party/miniz-port','-I',ROOT/'third_party/miniz','-include',ROOT/'third_party/miniz-port/config74.h','-c',ROOT/source,'-o',obj]);objects.append(obj)
 dll=out/'files.dll';command([tools['lld-link'],'/dll','/noentry','/nodefaultlib','/timestamp:0','/out:'+str(dll),'/export:v6_format','/export:v6_mkdir','/export:v6_mount',*objects]);lib=c.CDLL(str(dll));Alloc=c.CFUNCTYPE(c.c_void_p,c.c_void_p,c.c_size_t);Free=c.CFUNCTYPE(None,c.c_void_p,c.c_void_p);Failure=c.CFUNCTYPE(None,c.c_char_p);Size=c.CFUNCTYPE(c.c_size_t,c.c_void_p);live={};state=dict(bytes=0,peak=0,bad=False)
 @Alloc
 def allocate(context,n):
  b=c.create_string_buffer(n);address=c.addressof(b);live[address]=(b,n);state['bytes']+=n;state['peak']=max(state['peak'],state['bytes']);return address
 @Free
 def release(context,address):
  if address not in live:state['bad']=True;return
  state['bytes']-=live.pop(address)[1]
 @Size
 def size(address):return live[address][1]
 @Failure
 def failure(message):(out/'unexpected-refusal.json').write_bytes(json.dumps(dict(passed=False,error=message.decode())).encode());os._exit(87)
 lib.init147.argtypes=[Alloc,Free,Failure];lib.init147(allocate,release,failure);lib.open147.argtypes=[c.c_void_p,c.c_uint];lib.cost147.argtypes=[c.c_char_p];lib.set147.argtypes=[c.c_char_p,c.c_char_p];lib.files_init147.argtypes=[c.POINTER(Volume),Size,c.c_void_p,c.c_uint];lib.journal_data147.restype=c.c_void_p
 lib.v6_format.argtypes=[c.POINTER(Volume)];lib.v6_mkdir.argtypes=[c.POINTER(Volume),c.c_char_p];lib.v6_mount.argtypes=[c.POINTER(Volume)]
 from registry147_adapter import create
 registry,cleanup,registry_state=create();lib.files_registry147.argtypes=[type(registry)];lib.files_registry147(registry)
 originals=json.loads((ROOT/'evidence/M14/7/development/cab-host-initial.json').read_text(encoding='utf-8'))['originals'];metadata=json.loads((ROOT/'evidence/M14/7/development/msi-tables147.json').read_text(encoding='utf-8-sig'))['packages'];checks=0;samples=[]
 packages=[ROOT/'third_party/7zip/7z2606-x64.msi',Path(os.environ['LOCALAPPDATA'])/'EngacerOS/Research/M14/0/npp.8.9.9.1.Installer.x64.msi']
 packages.append(packages[1])
 try:
  controls={}
  damaged=bytearray(packages[0].read_bytes())
  assert damaged.count(b'MSCF')==1
  offset=damaged.index(b'MSCF')
  damaged[offset]^=1
  data=c.create_string_buffer(bytes(damaged))
  lib.open147(data,len(damaged))
  assert lib.set147(b'ALLUSERS',b'1')==0 and lib.set147(b'Privileged',b'1')==0
  lib.cost147(b'C:\\Users\\Owner')
  disk=storage.Disk(bytearray(64*1024*1024))
  v=disk.volume()
  assert lib.v6_format(c.byref(v))==0
  for path in (b'/Applications',b'/Applications/Windows'):
   assert lib.v6_mkdir(c.byref(v),path)==0
  lib.files_init147(c.byref(v),size,data,len(damaged))
  refusal=lib.install_controller147()
  assert refusal==13,refusal
  lib.files_close147();lib.close147()
  v=disk.volume()
  assert lib.v6_mount(c.byref(v))==0
  residual=[e.path for e in v.entries if e.kind==1]
  assert not residual,residual[:5]
  assert not live and not state['bad']
  controls['damaged_cab']=dict(offset=offset,sha256=hashlib.sha256(damaged).hexdigest(),
                               status=refusal,files_after_remount=residual)
  for index,package in enumerate(packages):
   raw=package.read_bytes();data=c.create_string_buffer(raw);lib.open147(data,len(raw));assert lib.set147(b'ALLUSERS',b'1')==0 and lib.set147(b'Privileged',b'1')==0;
   if index==2:assert lib.set147(b'NPP_LANG',b'french')==0
   lib.cost147(b'C:\\Users\\Owner')
   disk=storage.Disk(bytearray(64*1024*1024));v=disk.volume();assert lib.v6_format(c.byref(v))==0
   foreign=b'/Applications/Windows/{5938F322-051C-4237-81E9-000000000001}'
   for path in [b'/Applications',b'/Applications/Windows',foreign]:assert lib.v6_mkdir(c.byref(v),path)==0
   lib.files_init147(c.byref(v),size,data,len(raw));before=hashlib.sha256(disk.data).digest();base=state['bytes']
   if index<2:
    for shape in range(2 if index==0 else 3):assert lib.install_order_fixture147(shape)==50 and hashlib.sha256(disk.data).digest()==before;checks+=2
   if index==0:lib.fault_publication1412()
   status=lib.install_unknown_body147() if index==2 else lib.install_controller147()
   if index==2:
    lib.get147.argtypes=[c.c_char_p];lib.get147.restype=c.c_char_p
    admission=lib.actions_probe147(1);assert admission==0,(admission,lib.get147(b'CopyNativeLangAction'));checks+=1
    for language in [b'../french',b'french" & bad',b'%PATH%',b'not-a-payload']:
     assert lib.set147(b'NPP_LANG',language)==0;assert lib.actions_probe147(1)!=0;assert hashlib.sha256(disk.data).digest()==before;checks+=3
    assert lib.set147(b'NPP_LANG',b'french')==0;assert lib.set147(b'Installed',b'1')==0;assert lib.set147(b'REMOVE',b'ALL')==0;assert lib.actions_probe147(2)==0;checks+=4
    assert lib.set147(b'Installed',b'')==0 and lib.set147(b'REMOVE',b'')==0;assert lib.actions_probe147(1)==0;checks+=2
    assert status==50 and hashlib.sha256(disk.data).digest()==before;(samples.append(dict(package=package.name,qualified_copy_command_admission=True,unknown_body_refused_before_effects=True)));checks+=3;lib.files_close147();lib.close147();continue
   if index==0:
    interrupted=status
    assert interrupted==1117 and lib.keep147()==2
    lib.files_close147()
    v=disk.volume()
    assert lib.v6_mount(c.byref(v))==0
    lib.files_init147(c.byref(v),size,data,len(raw))
    paths=[e.path for e in v.entries if e.kind==1]
    assert sum(p.endswith(b'/.EngacerMSI/finalize.bin') for p in paths)==1
    assert not any(p.endswith((b'/product.bin',b'/transaction.bin')) for p in paths)
    unchanged=hashlib.sha256(disk.data).digest()
    lib.set_install_generation1412(2)
    wrong_generation=lib.finish_publication1412()
    assert wrong_generation==13 and hashlib.sha256(disk.data).digest()==unchanged
    lib.set_install_generation1412(1)
    status=lib.finish_publication1412()
    assert lib.finish_publication1412()==2
    controls['publication']=dict(interrupted=interrupted,ready_after_remount=True,
                                 wrong_generation=wrong_generation,resume=status)
    checks+=5
   assert status==0,(status,registry_state)
   lib.set_install_generation1412(2)
   assert lib.installed_read147()==13
   lib.set_install_generation1412(1)
   assert lib.installed_read147()==0;assert lib.verify147()==0;assert lib.keep147()==0;checks+=5
   n=lib.journal_bytes147();journal=c.string_at(lib.journal_data147(),n);assert struct.unpack_from("<Q",journal,920)==(1,);assert journal[72:104]==hashlib.sha256(journal[:72]+bytes(32)+journal[104:]).digest();root=b'/Applications/Windows/'+journal[104:144].split(b'\0')[0];entries={e.path:e for e in v.entries if e.kind};assert root+b'/product.bin'in entries and root+b'/.EngacerMSI/transaction.bin'not in entries;checks+=3
   assert entries[foreign].kind==2 and all(not name.startswith(foreign+b'/') for name in entries)
   reference=next(p for p in originals if p['package_sha256']==hashlib.sha256(raw).hexdigest());remaining=list(reference['all_file_sha256'].values());at=1024;files=0;links=0;registry_rows=0
   while at<n:
    kind,count=struct.unpack_from('<II',journal,at)
    if kind in [1,3]:
     relative=journal[at+8:at+264].split(b'\0')[0];digest=journal[at+264:at+296].hex();length,flags=struct.unpack_from('<QI',journal,at+296);basepath=root if kind==1 else b'/Data/Windows/Common/Programs'if flags else b'/Users/Owner';entry=entries[basepath+b'/'+relative];actual=hashlib.sha256(disk.data[entry.first*4096:entry.first*4096+entry.size]).hexdigest();assert actual==digest and length==entry.size;checks+=2
     if kind==1 and flags==1:assert actual in remaining;remaining.remove(actual);files+=1;checks+=1
     elif kind==3:links+=1
    elif kind==2:registry_rows+=1
    at+=count
   tables=next(p['tables']for p in metadata if p['file']==package.name);enabled={r[0]for r in tables['Feature']if 0<int(r[5])<=1};selected_components={r[1]for r in tables['FeatureComponents']if r[0]in enabled};expected_registry=sum(r[5]in selected_components for r in tables['Registry'])
   assert not remaining and files==(106 if index==0 else 217) and links==(2 if index==0 else 1) and registry_rows==expected_registry,(package.name,len(remaining),files,links,registry_rows);checks+=4
   # Existing product refuses before any filesystem or registry publication.
   disk_before=hashlib.sha256(disk.data).digest();allocated=state['bytes'];assert lib.install_controller147()==1638;assert hashlib.sha256(disk.data).digest()==disk_before and state['bytes']==allocated;checks+=3
   assert lib.installed_undo_registry147()==0;checks+=1
   samples.append(dict(package=package.name,sha256=hashlib.sha256(raw).hexdigest(),payloads=files,shortcuts=links,registry_rows=registry_rows,journal_bytes=n,journal_sha256=hashlib.sha256(journal).hexdigest(),registered_after_verification=True,duplicate_refused=True));lib.files_close147();lib.close147();assert not live and state['bytes']==0 and not state['bad'];checks+=1
  from msi_environment1412_fixture import build
  dependency = build(out/'owner-component.msi', dependency=True)
  for component_package in (packages[0], dependency):
   raw = component_package.read_bytes()
   data = c.create_string_buffer(raw)
   disk = storage.Disk(bytearray(64 * 1024 * 1024))
   v = disk.volume()
   assert lib.v6_format(c.byref(v)) == 0
   base = b'/Applications/Windows/'
   owner = b'{5938F322-051C-4237-81E9-000000000001}'
   neighbor = b'{5938F322-051C-4237-81E9-000000000002}'
   for path in (b'/Applications',base[:-1],base+owner,base+neighbor):
    assert lib.v6_mkdir(c.byref(v),path)==0
   lib.open147(data,len(raw))
   assert lib.set147(b"ALLUSERS",b"1")==0 and lib.set147(b"Privileged",b"1")==0
   lib.cost147(b'C:\\Users\\Owner')
   lib.files_component1412.argtypes=[c.c_char_p]
   assert lib.files_component1412(owner)==1
   lib.files_init147(c.byref(v),size,data,len(raw))
   status=lib.install_controller147()
   assert status==0,(status,registry_state)
   assert lib.installed_read147()==0 and lib.verify147()==0 and lib.keep147()==0
   journal=c.string_at(lib.journal_data147(),lib.journal_bytes147())
   component=journal[104:144].split(bytes(1))[0]
   assert journal[928:966]==owner
   root=base+owner+b'/Dependencies/'+component
   entries={entry.path for entry in v.entries if entry.kind}
   assert root+b'/product.bin' in entries and root+b'/7z.exe' in entries
   assert root+b'/.EngacerMSI/finalize.bin' not in entries and root+b'/.EngacerMSI/transaction.bin' not in entries
   assert all(not path.startswith(base+neighbor+b'/') for path in entries)
   links={path for path in entries if path.endswith(b'.lnk')}
   assert len(links)==(2 if component_package==packages[0] else 0)
   assert all(path.startswith(root+b'/') for path in links)
   if component_package==packages[0]:
    lib.sibling_conflict147.argtypes=[c.c_char_p,c.c_char_p]
    assert root+b'/7z.dll' in entries
    conflict=lib.sibling_conflict147(neighbor,b'7z.dll')
    missing=lib.sibling_conflict147(neighbor,b'absent.dll')
    assert (conflict,missing)==(-183,0),(conflict,missing)
    controls['sibling_dll']=dict(existing=conflict,missing=missing)
   assert lib.remove_controller147()==0
   entries={entry.path for entry in v.entries if entry.kind}
   assert root not in entries and root+b'.done' not in entries and not links.intersection(entries)
   assert base+owner in entries and base+neighbor in entries
   assert all(not path.startswith(base+neighbor+b'/') for path in entries)
   lib.files_close147();lib.close147();assert not live and not state['bad']
   samples.append(dict(package=component_package.name,app_local_payloads=True,owner_bound_journal=True,
                       neighbor_untouched=True,private_shortcuts=len(links),scoped_removal=True))
   checks+=14
  assert not registry_state['error'];report=dict(passed=True,legacy_check_counter=checks,scope='Production fresh-install controller, MSI/CAB, V6 and kernel stream/rename routines with confined real Windows registry adapter; host supporting test only, native follow-up for authored false-condition Notepad++ actions, removal and selected original custom-action command admission passes; original body execution remains native-only and separately unqualified',controls=controls,packages=samples,peak_host_tracked_bytes=state['peak'],retained_host_tracked_bytes=state['bytes'],sources={p:hashlib.sha256((ROOT/p).read_bytes()).hexdigest()for p in sources+['kernel/windows8/'+f+'.inc' for f in ('stream147','hash-file8','patch-source1412','dependency-library1412','path-core143')]+['kernel/windows8/path-access147.inc','include/engine/winproduct147.h','tests/m14/install147_host.py','tests/m14/plan147_host.c','tests/m14/registry147_adapter.py','tests/m14/msi_environment1412_fixture.py','tools/build/bearssl.py','user/windows8/msi-install147.h','user/windows8/msi-condition147.h','kernel/windows8/transaction147.inc']});(out/'results.json').write_bytes((json.dumps(report,indent=2)+'\n').encode());print('PASS original MSI fresh-install controller',controls)
 finally:cleanup()
if __name__=='__main__':main()
