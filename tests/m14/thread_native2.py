"""Execute synthetic Windows threading code in the actual CPL3 runtime."""
import argparse,hashlib,json,os,re,struct,sys,time,traceback
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--image-revision',default='stage2')
parser.add_argument('--preemption',action='store_true')
parser.add_argument('--cycles',type=int,choices=range(1,21),default=20)
args=parser.parse_args() if Path(sys.argv[0]).resolve()==Path(__file__).resolve() else parser.parse_args([])
revision=args.image_revision
if revision!='stage2' and not re.fullmatch(r'stage13[a-z0-9]{0,8}',revision):
 parser.error('--image-revision must identify stage2 or an isolated stage 13 image')
os.environ['ENGACER12_IMAGE']='EngacerOS-M14'+revision.upper()
sys.path[:0]=[str(ROOT/'tests/m12'),str(ROOT/'tests/m13')]
import taskbar_observe as t
ui=t.ui;c=t.c;f=t.f
import capture14,observer8
capture14.bind(ui);observer8.bind(ui)
from access_fixtures16 import clone
from fixture1 import library,StoppedDisk
from build_fixtures2 import build

sleep_observations=[]

def require(condition, detail):
 if not condition:raise AssertionError(detail)

def check_preemption(text):
 lines=text.splitlines()
 require('M142_CPU_ONLY_32_HANDOFFS_PASS' in lines,text)
 require([line for line in lines if line.startswith('M142_PRIORITY_ORDER')]==
         ['M142_PRIORITY_ORDER 0 1','M142_PRIORITY_ORDER 1 0'],text)

def task(g,p,action):
 at=len(g.log());p.desktop(action,True,settle=False);g.wait('M8_CPL3_CREATED',at)
 deadline=time.monotonic()+180
 while time.monotonic()<deadline:
  if 'M8_JOB_DONE' in g.log()[at:] or 'M8_JOB_FAILED' in g.log()[at:]:break
  if action==12005:
   raw=ui.memory(g,ui.symbol('info8',installed=True)[0]+496,1024)
   if b'M142_SLEEP_IDLE_BEGIN' in raw:
    halted=g.qmp('human-monitor-command',{'command-line':'info registers -a'}).count('HLT=1')
    sleep_observations.append(halted)
  time.sleep(.03)
 else:raise TimeoutError('Windows threading probe did not finish')
 p.drain();raw=ui.memory(g,ui.symbol('info8',installed=True)[0],496+16384)
 text=raw[496:].split(b'\0')[0].decode(errors='replace')
 require(struct.unpack_from('<I',raw)[0]==2,(raw[:40].hex(),raw[304:496].split(b'\0')[0].decode(errors='replace'),text,g.log()[at:]))
 return text

def main():
 stage=ROOT/'build/m14-native'/revision
 out=stage/('thread-preemption' if args.preemption else 'threads');out.mkdir(parents=True,exist_ok=True)
 (out/'results.json').unlink(missing_ok=True)
 meta=json.loads(ui.manifest_path12().read_text(encoding='utf-8'))
 baseline=json.loads((stage/'compact/results.json').read_text(encoding='utf-8'))
 require(baseline['passed'] and baseline['build_id']==meta['build_id'],"baseline['passed'] and baseline['build_id']==meta['build_id']")
 iso=ui.iso_path12()
 require(baseline['iso_sha256']==meta['artifacts'][iso.name]['sha256']==ui.q.digest(iso),
         'Installed baseline ISO hash differs')
 source=Path(os.environ['LOCALAPPDATA'])/f'EngineOS/Tests/M6/m141-{revision}-compact'/baseline['owned_fixture']/'owned.img'
 work,disk,cloned=clone(ui,source,'m142-threads');report=dict(passed=False,revision=revision,build_id=meta['build_id'],iso_sha256=baseline['iso_sha256'],source_commit=meta.get('source_commit'),synthetic=True,checks=[])
 product='/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}'
 try:
  boot=ui.guest(work/'prepare',disk,media='installed',ready='M7_DESKTOP_READY',ram=128);ui.s.normal_boot(boot)
  with boot as g:
   g.wait('M7_DESKTOP_READY build='+meta['build_id'])
   p=ui.Pointer(g);p.drain();c.key(g,'esc');t.close_all(g,p);t.launch(g,p,'windows apps',19);p.desktop(12001,True);task(g,p,12003)
  fixtures=build(revision,args.preemption);mounted=StoppedDisk(disk,library())
  try:mounted.put(product+'/7z.exe',(fixtures/'threads.exe').read_bytes())
  finally:mounted.close()
  boot=ui.guest(work/'probe',disk,media='installed',ready='M7_DESKTOP_READY',ram=128);ui.s.normal_boot(boot)
  with boot as g:
   g.wait('M7_DESKTOP_READY build='+meta['build_id'])
   p=ui.Pointer(g);p.drain();c.key(g,'esc');t.close_all(g,p);t.launch(g,p,'windows apps',19)
   text=task(g,p,12005);require('M142_THREADS_TLS_WAIT_SLEEP_LOCK_PASS' in text,text)
   if args.preemption:check_preemption(text)
   before=f.stats(g)[0];samples=[]
   for n in range(args.cycles):
    text=task(g,p,12005);require('M142_THREADS_TLS_WAIT_SLEEP_LOCK_PASS' in text,text)
    if args.preemption:check_preemption(text)
    delta=f.stats(g)[0]-before;require(delta==0,(n,delta))
    samples.append(dict(turn=n+1,retained_pages=delta))
   require(2 in sleep_observations,sleep_observations)
   report.update(samples=samples,sleep_cpu_halt_observations=sleep_observations,output=text,fixture_sha256=hashlib.sha256((fixtures/'threads.exe').read_bytes()).hexdigest())
   report['checks']=['4 genuine Windows threads per process','suspended start and resume','real timed sleeps','wait-all joins and zero-timeout','distinct thread IDs','recursive contended critical sections','per-thread dynamic TLS isolation','real thread return codes','24 sequential thread-close/reuse cycles within each process','wait-all preserves unsatisfied object states','named event independent handles','auto/manual reset and event producer wake','semaphore limit and consumption','one-shot/periodic timers and cancellation',f'{args.cycles} repeated process closes retain zero pages']
   if args.preemption:report['cpu_only_handoffs_per_run']=32
   t.close_all(g,p);t.launch(g,p,'clock',8);t.close_all(g,p);(out/'native.log').write_text(g.log(),encoding='utf-8')
  report['passed']=True
 except Exception:report['error']=ui.q.clean(traceback.format_exc());raise
 finally:
  (out/'results.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8');print(json.dumps(report,indent=2),flush=True)
if __name__=='__main__':main()
