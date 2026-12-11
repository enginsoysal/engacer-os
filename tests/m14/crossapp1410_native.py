"""Exercise native cross-AppId DLL, registry and temporary-file denial in QEMU."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import sys
import traceback

import replay7

ROOT=Path(__file__).resolve().parents[2]
BASE=Path(os.environ['LOCALAPPDATA'])/'EngineOS/Tests/M6'
A='/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}'
B='/Applications/Windows/{A23B657D-838B-4C9B-8F9D-386E50C1A76B}'

def digest(path):
 h=hashlib.sha256()
 with path.open('rb') as stream:
  while block:=stream.read(1024*1024):h.update(block)
 return h.hexdigest()

def main():
 parser=argparse.ArgumentParser(description=__doc__)
 parser.add_argument('--source-disk',type=Path,required=True,
                     help='Previously qualified disposable app A/B disk under EngineOS/Tests/M6')
 args=parser.parse_args()
 source=args.source_disk.resolve()
 if not source.is_relative_to(BASE.resolve()) or not source.is_file():
  parser.error('Source disk must be an owned EngineOS test image')
 replay7.REPLACEMENTS += [('EngacerOS-M14STAGE7','EngacerOS-M14STAGE13X'),
                          ('M14-STAGE7-VM-v1','M14-STAGE13X-VM-v1'),
                          ('m14stage7','m14stage13x')]
 loader=replay7.ReplayLoader();sys.meta_path.insert(0,loader)
 try:
  from window144_native import ui,c,f,t,clone,StoppedDisk,task
  from fixture1 import library
  from crossapp1410_build import build
  meta=json.loads(ui.manifest_path12().read_text(encoding='utf-8'))
  base=json.loads((ROOT/'build/m14-native/stage13x/compact-bios/results.json').read_text(encoding='utf-8'))
  assert base['passed'] and base['build_id']==meta['build_id']
  work,disk,cloned=clone(ui,source,'m14-2612-02-cross-app')
  app=build().read_bytes()
  private_fixtures=ROOT/'build/m14-native/stage10/private-storage-fixtures'
  if not (private_fixtures/'A/bundle-test.dll').is_file():
   from private1410_build import build as build_private
   private_fixtures=build_private()
  dlls={marker:(private_fixtures/marker/'bundle-test.dll').read_bytes()
        for marker in ('A','B')}
  out=ROOT/'build/m14-native/stage13x/crossapp1410';out.mkdir(parents=True,exist_ok=True)
  c.OUT=out
  disk_lib=library(['remove'])
  mounted=StoppedDisk(disk,disk_lib)
  try:
   for root,filename,marker in ((A,'7z.exe','A'),(B,'isolation.exe','B')):
    root_exists=any(entry.kind==2 and entry.path.decode()==root for entry in mounted.volume.entries)
    if not root_exists:
     from pathlib import PurePosixPath
     for folder in (root,root+'/System',root+'/System/System32'):
      assert mounted.lib.v6_mkdir(__import__('ctypes').byref(mounted.volume),folder.encode()) in (0,4)
    mounted.put(root+'/'+filename,app)
    sidecar=root+'/'+filename+'.deps'
    if any(entry.kind==1 and entry.path.decode()==sidecar for entry in mounted.volume.entries):
     assert mounted.lib.v6_remove(__import__('ctypes').byref(mounted.volume),sidecar.encode())==0
    mounted.put(root+'/System/System32/bundle-test.dll',dlls[marker])
   assert A+'/7z.exe' in {entry.path.decode() for entry in mounted.volume.entries if entry.kind==1}
   assert B+'/isolation.exe' in {entry.path.decode() for entry in mounted.volume.entries if entry.kind==1}
  finally:mounted.close()

  def start(name,disk_image=None):
   guest=ui.guest(work/name,disk if disk_image is None else disk_image,media='installed',ready='M7_DESKTOP_READY',ram=128)
   ui.s.normal_boot(guest)
   return guest
  def front(guest):
   pointer=ui.Pointer(guest);pointer.drain();c.key(guest,'esc');t.close_all(guest,pointer)
   t.launch(guest,pointer,'windows apps',19)
   return pointer
  def choose_file(guest,pointer,path):
   row=f.entries(guest)[path]['index']
   for _ in range(128):
    if any(control[5]==55000+row for control in f.controls(guest)):
     pointer.desktop(55000+row,True);return
    pointer.desktop(54023,True)
   raise AssertionError('File missing from picker: '+path)
  report={'passed':False,'milestone':'2612.02','scope':'QEMU native x64 AppId A attempts B private DLL, registry value and temp file',
          'build_id':meta['build_id'],'source_commit':meta['source_commit'],'source_disk_sha256':digest(source),
          'clone':cloned,'fixture_sha256':hashlib.sha256(app).hexdigest(),
          'dll_sha256':{k:hashlib.sha256(v).hexdigest() for k,v in dlls.items()},'checks':[]}
  try:
   with start('cross-app') as guest:
    pointer=front(guest)
    pointer.desktop(12208,True)
    entries=f.entries(guest);roots=sorted((A,B),key=lambda root:entries[root]['index'])
    app_actions=sorted(control[5] for control in f.controls(guest) if 12200<=control[5]<12208)
    report['app_list']={'roots':roots,'available_actions':app_actions}
    pointer.desktop(12200+roots.index(B),True)
    pointer.desktop(12301,True)
    choose_file(guest,pointer,B+'/isolation.exe')
    output_b=task(guest,pointer,54011)
    (out/'app-b-serial.log').write_text(guest.log(),encoding='utf-8')
    assert 'M2612_02_APP_B_HANDLE_EXPORTED' in output_b,output_b
    report['checks'].append({'app':'B','handle_exported_to_user_documents':True})
    pointer.desktop(12208,True)
    entries=f.entries(guest);roots=sorted((A,B),key=lambda root:entries[root]['index'])
    pointer.desktop(12200+roots.index(A),True)
    pointer.desktop(12301,True)
    choose_file(guest,pointer,A+'/7z.exe')
    output_a=task(guest,pointer,54011)
    (out/'app-a-serial.log').write_text(guest.log(),encoding='utf-8')
    assert 'M2612_02_APP_A_CROSS_ACCESS_DENIED' in output_a,output_a
    report['checks'].append({'app':'A','foreign_dll_open_denied':True,'foreign_temp_open_denied':True,
                             'foreign_registry_backing_open_denied':True,'foreign_registry_handle_rejected':True,
                             'same_name_registry_value_remained_A':True,'foreign_value_buffer_unchanged':True})
    (out/'app-a-serial.log').write_text(guest.log(),encoding='utf-8')
   report['negative_controls']=[]
   for kind,assertion in (('dll',78),('temp',79),('registry',80)):
    control_work,control_disk,control_clone=clone(ui,source,'m14-2612-02-shared-'+kind)
    variant=build(shared=kind).read_bytes()
    control_volume=StoppedDisk(control_disk,disk_lib)
    try:
     control_volume.put(A+'/7z.exe',variant)
     control_volume.put('/Users/Owner/Documents/shared-'+kind+'.bin',b'shared-path-negative-control')
     stale=A+'/7z.exe.deps'
     if any(entry.kind==1 and entry.path.decode()==stale for entry in control_volume.volume.entries):
      assert control_volume.lib.v6_remove(__import__('ctypes').byref(control_volume.volume),stale.encode())==0
    finally:control_volume.close()
    with start('shared-'+kind,control_disk) as guest:
     pointer=front(guest);pointer.desktop(12208,True)
     entries=f.entries(guest);roots=sorted((A,B),key=lambda root:entries[root]['index'])
     pointer.desktop(12200+roots.index(A),True);pointer.desktop(12301,True)
     choose_file(guest,pointer,A+'/7z.exe')
     try:
      output=task(guest,pointer,54011)
     except AssertionError as error:
      assert f'M2612_FAIL_{assertion:03d}' in str(error),str(error)
     else:raise AssertionError(f'{kind} shared-path control did not break its deny assertion: {output}')
     (out/f'shared-{kind}-serial.log').write_text(guest.log(),encoding='utf-8')
    report['negative_controls'].append({'shared_resource':kind,'expected_failed_assertion':assertion,
                                        'source_disk_clone':control_clone,'assertion_failed_as_expected':True})
   report['passed']=True
  except Exception:
   report['error']=traceback.format_exc()
   raise
  finally:
   (out/'results.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
   print(json.dumps(report,indent=2),flush=True)
 finally:sys.meta_path.remove(loader)

if __name__=='__main__':main()
