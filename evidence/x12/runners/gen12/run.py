from pathlib import Path
import os,sys,struct,inspect,time,re,subprocess
from contextlib import contextmanager
w=Path(__file__).resolve().parent
os.environ['LOCALAPPDATA']=str(w)
sys.path.insert(0,str(Path('tests/m14').resolve()))
from h10_guest import *
from helper261204_baseline_qemu import files
import fixture1
if not __debug__: raise RuntimeError('Assertions required')
src=Path(sys.argv[1]).resolve()
out=w/sys.argv[2]
out.mkdir()
release='--release' in sys.argv
if release:sys.argv.remove('--release')
desktop.c.OUT=out
manifest=load(Path('dist/m14local-build-manifest.json'))
pin=load(src.parent/'pin.json')
PIN.update(pin)
media()
assert all(digest(Path('dist')/k)==v['sha256'] for k,v in manifest['artifacts'].items() if k.endswith(('.map','.elf')))
fixture=Path(sys.argv[3]).resolve()
data=load(fixture/'fixtures.json')
save(out/'fixtures.json',data)
save(out/'pin.json',pin)
A,B,G=['/Applications/Windows/'+data[k]['guid'] for k in ('alpha','beta','gamma')]
C=A+'/Dependencies/'+data['gamma']['guid']
D='/Users/Owner/Downloads/'
gen='/Data/Windows/InstallGenerations/'
def state(phase):
 with clone.open('rb') as f:
  _,entries=catalog(f)
  contents={k:read(f,v) for k,v in entries.items() if k.startswith((A+'/',B+'/',G+'/',gen)) and k not in (A,B,G) and v[3]==1}
 snap={k:sha(v) for k,v in contents.items()}
 save(out/(phase+'.json'),snap)
 print(phase,'files',len(snap),flush=True)
 return snap
@contextmanager
def boot(phase):
 print(phase,'boot',flush=True)
 vm=ui.guest(work/phase,clone,media='installed',ready='M7_DESKTOP_READY',ram=512,extra=['-cpu','max,x2apic=off,rdrand=on'])
 ui.s.normal_boot(vm)
 old=vm.wait
 vm.wait=lambda message,after=0,timeout=240:old(message,after,timeout)
 save(out/(phase+'-args.json'),vm.args)
 try:
  with vm as g:
   g.sock.settimeout(45)
   assert 'M7_DESKTOP_READY build='+pin['build'] in g.log()
   p=ui.Pointer(g);p.drain()
   desktop.c.key(g,'esc');desktop.close_all(g,p)
   try:yield g,p
   except BaseException:
    shot(g,out,phase+'-failure')
    raise
 finally:
  if vm.serial.exists():
   serial=vm.serial.read_bytes()
   (out/(phase+'.log')).write_bytes(serial)
   pattern=rb'QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE'
   assert all(re.search(pattern,s,re.I) for s in (b'M8_JOB_FAILED code=0x000000000000045d',b'status=1117',b'M45_AHCI_CONTROLLER_QUARANTINED'))
   hits=[s.decode(errors='replace') for s in serial.splitlines() if re.search(pattern,s,re.I)]
   save(out/(phase+'-1117.json'),hits)
   assert not hits,hits
def install(g,p,name):
 print('install',name,flush=True)
 desktop.launch(g,p,'files',1)
 files.visit(g,p,D[:-1])
 at=len(g.log())
 files.double(g,p,files.item(g,p,name+'.msi'))
 g.wait('M8_CPL3_CREATED',at,60);g.wait('M8_JOB_DONE',at,100);p.drain()
 print(task(g,p,12003,timeout=420)[-240:],flush=True)
 assert '/Applications/Windows/'+data[name]['guid']+'/product.bin' in files.entries(g)
if len(sys.argv)>4:
 ref=w/sys.argv[4]
 work,clone,proof=copy_sparse(disk(ref),'gen12')
 assert proof['clone_sha256']==proof['source_sha256']==load(ref/'first.json')['disk']
 (out/'disk').write_text(str(clone))
 assert load(ref/'fixtures.json')==data and load(ref/'pin.json')==pin
else:
 base=load(src/'base.json')
 work,clone,proof=copy_sparse(disk(src),'gen12')
 assert proof['clone_sha256']==proof['source_sha256']==base['disk'] and base['iso']==pin['iso']
 (out/'disk').write_text(str(clone))
 ctx=dict(vars(fixture1),WindowsPath=Path)
 exec(inspect.getsource(fixture1.library).replace("ROOT/'build/m14-native/host-volume'",repr(out)),ctx)
 v=StoppedDisk(clone,ctx['library']())
 try:
  for name in ('alpha','beta','gamma'):
   pkg=(fixture/(name+'.msi')).read_bytes()
   assert sha(pkg)==data[name]['msi']
   v.put(D+name+'.msi',pkg)
 finally:v.close()
 with boot('standard') as (g,p):
  install(g,p,'alpha')
  desktop.close_all(g,p)
  install(g,p,'beta')
  shot(g,out,'installed')
save(out/'first.json',dict(proof=proof,disk=digest(clone)))
before=state('before')


exec((w/'change.py').read_text())
