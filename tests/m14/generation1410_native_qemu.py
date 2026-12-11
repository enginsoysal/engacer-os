"""Install the exact stage13 ISO and attempt a live stale-handle rollover."""
import hashlib,json,os,struct,sys,time,traceback
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]
os.environ['ENGACER12_IMAGE']='EngacerOS-M14Q261203'
sys.path[:0]=[str(ROOT/'tests/m12'),str(ROOT/'tests/m13'),str(ROOT/'tests/m14')]
import ui
import taskbar_observe as desktop
import files_observe as files
from access_fixtures16 import clone
from fixture1 import library,StoppedDisk
from generation1410_probe_build import build
from apps_native4 import task

A='/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}'
PRODUCT=A.rsplit('/',1)[-1]
MSI='/Users/Owner/Downloads/7z2606-x64.msi'

def wizard(g,p,action):
 n=ui.integer(g,'controls');raw=ui.memory(g,ui.symbol('buttons',480)[0],n*20)
 rows=[struct.unpack_from('<5I',raw,i*20) for i in range(n) if struct.unpack_from('<I',raw,i*20+16)[0]==action]
 if len(rows)!=1:raise AssertionError(('wizard control',action,n))
 x,y,w,h,_=rows[0];at=len(g.log());p.logical(x+w//2,y+h//2)

def front(g,p):
 p.drain();desktop.c.key(g,'esc');desktop.close_all(g,p);desktop.launch(g,p,'windows apps',19)

def choose_file(g,p,path):
 row=files.entries(g)[path]['index']
 for _ in range(128):
  if any(control[5]==55000+row for control in files.controls(g)):
   p.desktop(55000+row,True);return
  p.desktop(54023,True)
 raise AssertionError('File absent from application picker: '+path)

def choose_installer(g,p):
 p.desktop(12013,True);assert desktop.c.flag(g,'picker12')==9
 p.desktop(54019,True);desktop.c.key(g,'ctrl','a');desktop.c.type_text(g,'/Users/Owner/Downloads');desktop.c.key(g,'ret');p.drain()
 choose_file(g,p,MSI);p.desktop(54011,True)
 assert 'M147_NATIVE_MSI_READ_ONLY_PLAN_PASS' in task(g,p,12000)

def worker_output(guest):
 address=ui.symbol('info8',installed=True)[0]
 raw=ui.memory(guest,address,496+16384)
 return raw[496:].split(b'\0',1)[0].decode(errors='replace')

def wait_for_open_handles(guest, marker):
 deadline=time.monotonic()+30
 while time.monotonic()<deadline:
  output=worker_output(guest)
  if 'M2612_03_BASELINE_HANDLES_VERIFIED' in output:
   return output
  if 'M142_CHILD_EXIT' in guest.log()[marker:]:
   raise AssertionError('Helper exited before the baseline reads: '+output)
  time.sleep(.25)
 raise TimeoutError('No verified handle reads from the active helper')

def verify_reinstall(ui, work, disk, out, report):
 record='/Data/Windows/InstallGenerations/'+PRODUCT
 def generation():
  return struct.unpack('<Q',ui.s.s.document(disk,record,8))[0]
 def boot(name):
  guest=ui.guest(work/name,disk,media='installed',ready='M7_DESKTOP_READY',ram=128)
  ui.s.normal_boot(guest)
  return guest
 before=generation()
 assert before>0
 with boot('ordinary-removal') as guest:
  pointer=ui.Pointer(guest);front(guest,pointer)
  pointer.desktop(12208,True);pointer.desktop(12200,True)
  pointer.desktop(12002,True);task(guest,pointer,12003,timeout=600)
  assert not any(path==A or path.startswith(A+'/') for path in files.entries(guest))
  (out/'removal.log').write_text(guest.log(),encoding='utf-8')
 removed=generation()
 assert removed==before,(before,removed)
 with boot('ordinary-reinstall') as guest:
  pointer=ui.Pointer(guest);front(guest,pointer)
  pointer.desktop(12001,True);task(guest,pointer,12003,timeout=600)
  assert A+'/product.bin' in files.entries(guest)
  assert '7-Zip' in task(guest,pointer,12005)
  (out/'reinstall.log').write_text(guest.log(),encoding='utf-8')
 after=generation()
 assert after==before+1,(before,removed,after)
 report['durable_generations']=[before,removed,after]
 report['passed']=True

def main():
 meta=json.loads(ui.manifest_path12().read_text(encoding='utf-8'))
 iso=ui.iso_path12();iso_sha=hashlib.sha256(iso.read_bytes()).hexdigest()
 assert iso_sha==meta['artifacts'][ui.IMAGE12+'.iso']['sha256']
 ordinary='--ordinary-reinstall' in sys.argv[1:]
 live_baseline='--live-baseline' in sys.argv[1:]
 reinstalled=live_baseline or '--reinstalled-control' in sys.argv[1:]
 unchanged=not live_baseline and (reinstalled or '--unchanged-control' in sys.argv[1:])
 assert not (ordinary and unchanged)
 mode='ordinary-reinstall' if ordinary else 'live-baseline' if live_baseline else 'reinstalled-control' if reinstalled else 'unchanged-control' if unchanged else 'native-qemu'
 out=ROOT/'evidence/2612/03/controlled-transition'
 out.mkdir(parents=True,exist_ok=True)
 if reinstalled:
  prior=json.loads((out.parent/'ordinary-reinstall/results.json').read_text(encoding='utf-8'))
  assert prior['passed'] and prior['build_id']==meta['build_id'] and prior['iso_sha256']==iso_sha
  fixture=prior['owned_fixture']
  assert len(fixture)==32 and all(ch in '0123456789abcdef' for ch in fixture)
  source=Path(os.environ['LOCALAPPDATA'])/'EngineOS/Tests/M6/m14-2612-03-live-generation'/fixture/'owned.img'
  work,disk,clone_receipt=clone(ui,source,'m14-2612-03-reinstalled-control')
  generation=struct.unpack('<Q',ui.s.s.document(disk,'/Data/Windows/InstallGenerations/'+PRODUCT,8))[0]
  assert generation==prior['durable_generations'][-1]>prior['durable_generations'][0]
 else:
  work=ui.q.new_work('m14-2612-03-live-generation');disk=ui.q.sparse_disk(work/'owned.img',2*1024**3)
 report={'passed':False,'milestone':'2612.03','build_id':meta['build_id'],'source_commit':meta['source_commit'],
         'iso_sha256':iso_sha,'scope':'Same-boot x64 process keeps private registry and user file handles open while UI removes and reinstalls App A at the same AppId and path.',
         'checks':[],'owned_fixture':work.name}
 try:
  if reinstalled:
   report.update(installation_generation=generation,fixture_clone=clone_receipt)
  else:
   with ui.guest(work/'install',disk,media='iso',ready='M6_WIZARD_READY',ram=128,resolution=(1280,800)) as g:
    p=ui.Pointer(g);p.drain();wizard(g,p,2);wizard(g,p,50011)
    for action in (2,100,2,2,2):wizard(g,p,action)
    start=wizard(g,p,2);g.wait('M6_INSTALL_PASS',start,300)
    start=len(g.log());wizard(g,p,84)
    if 'M7_DESKTOP_READY' not in g.log():g.wait('M7_DESKTOP_READY',start,180)
    report['checks'].append('Exact candidate ISO performs a real native installation.')
    (out/'install.log').write_text(g.log(),encoding='utf-8')
   boot=ui.guest(work/'catalog-app',disk,media='installed',ready='M7_DESKTOP_READY',ram=128);ui.s.normal_boot(boot)
   with boot as g:
    p=ui.Pointer(g);front(g,p);p.desktop(12001,True);task(g,p,12003,timeout=600)
    assert A+'/product.bin' in files.entries(g)
    report['checks'].append('Ordinary Windows Apps flow installs App A from its shipped catalog.')
  if ordinary:
   report['scope']='Ordinary catalog removal and same-path reinstall with durable generation readback and native 7-Zip execution.'
   verify_reinstall(ui,work,disk,out,report)
   return
  app=build(work/'probe-fixture')
  fresh=build(work/'fresh-probe-fixture',unchanged_control=True)
  record='/Data/Windows/InstallGenerations/'+PRODUCT
  before=struct.unpack('<Q',ui.s.s.document(disk,record,8))[0]
  assert before>0
  lib=library()
  mounted=StoppedDisk(disk,lib)
  try:
   entries={e.path.decode():e for e in mounted.volume.entries if e.kind==1}
   if A not in {e.path.decode() for e in mounted.volume.entries if e.kind==2}:
    raise RuntimeError('The shipped catalog did not create the expected App A installation fixture.')
   mounted.put(A+'/generation-fresh.exe',fresh.read_bytes())
   mounted.put(A+'/generation-probe.exe',app.read_bytes())
   mounted.put('/Users/Owner/Documents/generation-stale-handle.bin',b'held across install generation')
   report['probe_sha256']=hashlib.sha256(app.read_bytes()).hexdigest()
   report['fresh_probe_sha256']=hashlib.sha256(fresh.read_bytes()).hexdigest()
  finally:mounted.close()
  boot=ui.guest(work/'live',disk,media='installed',ready='M7_DESKTOP_READY',ram=128)
  ui.s.normal_boot(boot)
  with boot as g:
   p=ui.Pointer(g);front(g,p)
   p.desktop(12208,True);roots=sorted((r for r in (A,'/Applications/Windows/{A23B657D-838B-4C9B-8F9D-386E50C1A76B}') if r in desktop.f.entries(g)),key=lambda r:desktop.f.entries(g)[r]['index'])
   p.desktop(12200+roots.index(A),True);p.desktop(12301,True);choose_file(g,p,A+'/generation-probe.exe')
   if A+'/generation-probe.exe' not in files.entries(g):raise AssertionError('The probe is not visible in the live volume table.')
   assert 'M7_DESKTOP_READY build='+meta['build_id'] in g.log()
   marker=len(g.log())
   output=task(g,p,54011)
   assert 'M2612_03_BASELINE_HANDLES_VERIFIED' in output,output
   assert 'M2612_03_OLD_HANDLES_REJECTED' in output,output
   transition=f'Q261203_TRANSITION status=0x{0:016x} old=0x{before:016x} new=0x{before+1:016x}'
   assert g.log()[marker:].count(transition)==1,g.log()[-4000:]
   report['old_helper_output']=output
   front(g,p)
   p.desktop(12208,True);p.desktop(12200,True);p.desktop(12301,True)
   choose_file(g,p,A+'/generation-fresh.exe')
   output=task(g,p,54011)
   assert 'M2612_03_UNCHANGED_HANDLES_VERIFIED' in output,output
   report['fresh_helper_output']=output
   (out/'lifecycle.log').write_text(g.log(),encoding='utf-8')
  after=struct.unpack('<Q',ui.s.s.document(disk,record,8))[0]
  assert after==before+1,(before,after)
  report.update(passed=True,durable_generations=[before,after],
                scope='Controlled allocator transition with native stale and current handle verification.')
 except Exception:
  report['error']=ui.q.clean(traceback.format_exc())
  raise
 finally:
  if 'g' in locals() and hasattr(g,'log'):(out/'failure.log').write_text(g.log(),encoding='utf-8')
  (out/'results.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
  print(json.dumps(report,indent=2),flush=True)
if __name__=='__main__':main()
