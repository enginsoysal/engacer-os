"""Ordinary-input owned native baseline and M13 control journeys; no guest memory writes."""
import argparse, hashlib, json, os, struct, sys, time, traceback
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]
p=argparse.ArgumentParser();p.add_argument('--baseline',action='store_true');p.add_argument('--stage',type=int,default=1);p.add_argument('--profile',choices=['ordinary','compact','1024','150','4k'],default='ordinary');p.add_argument('--firmware',choices=['uefi','bios'],default='uefi')
p.add_argument('--image-revision', help='Isolated M14 development media revision')
p.add_argument('--media',choices=('iso','usb'),default='iso')
args=p.parse_args()
if args.image_revision:
 import re
 expected='stage'+str(args.stage)
 if args.baseline or not re.fullmatch(expected+r'[a-z][a-z0-9]*',args.image_revision) or len(args.image_revision)>16:
  p.error('Choose an isolated revision of the selected M14 stage')
if args.media=='usb' and (not args.image_revision or args.firmware!='uefi'):
 p.error('Choose an isolated UEFI development revision for the USB probe')
revision=args.image_revision or 'stage'+str(args.stage)
os.environ['ENGACER12_IMAGE']='EngacerOS-M12STAGE18' if args.baseline else f'EngacerOS-M14{revision.upper()}'
sys.path.insert(0,str(ROOT/'tests/m12'))
import ui
sys.path.insert(0,str(ROOT/'tests/m13'))
if not args.baseline:
 import capture14
 capture14.bind(ui)

def key(g,*keys):
 g.qmp('send-key',{'keys':[{'type':'qcode','data':k} for k in keys],'hold-time':50});time.sleep(.12);ui.Pointer(g).drain()
def wizard(g,ptr,action):
 n=ui.integer(g,'controls');raw=ui.memory(g,ui.symbol('buttons',480)[0],n*20)
 rows=[struct.unpack_from('<5I',raw,i*20)for i in range(n)if struct.unpack_from('<I',raw,i*20+16)[0]==action]
 if len(rows)!=1:raise AssertionError((action,n))
 x,y,w,h,_=rows[0];at=len(g.log());ptr.logical(x+w//2,y+h//2);return at
def shot(g,out,name,installed=False):
 ui.Pointer(g).drain();g.qmp('stop')
 try:ui.raw_shot(g,out,name,installed)
 finally:g.qmp('cont')
def main():
 if not args.baseline and not args.image_revision and (ROOT/f'evidence/M14/{args.stage}/publication-results.json').exists():
  raise AssertionError('Accepted stage is immutable')
 label='baseline' if args.baseline else revision
 profile_label=args.profile if args.firmware=='uefi' else args.profile+'-bios'
 if args.media=='usb':profile_label+='-usb'
 meta=json.loads(ui.manifest_path12().read_text(encoding='utf-8'))
 expected_hash=meta['artifacts'][ui.IMAGE12+'.iso']['sha256']
 digest=hashlib.sha256()
 with ui.iso_path12().open('rb') as image:
  for chunk in iter(lambda: image.read(1024*1024),b''):digest.update(chunk)
 actual_hash=digest.hexdigest()
 if actual_hash!=expected_hash:raise AssertionError('Test ISO bytes differ from the build manifest')
 out=ROOT/'build/m14-native'/label/profile_label;out.mkdir(parents=True,exist_ok=True)
 (out/'results.json').unlink(missing_ok=True)
 if args.media=='usb':
  usb=ROOT/'dist'/(ui.IMAGE12+'-usb.img')
  usb_hash=ui.q.digest(usb)
  if usb_hash!=meta['artifacts'][usb.name]['sha256']:
   raise AssertionError('Test USB bytes differ from the build manifest')
 resolution,ram,scale={'ordinary':((1920,1080),512,50011),'compact':((1280,800),128,50011),'1024':((1024,768),128,50011),'150':((1920,1200),512,50012),'4k':((3840,2160),1024,50013)}[args.profile]
 suite='m141-'+label+'-'+profile_label
 if len(suite)>32:suite='m-'+label+'-'+profile_label
 work=ui.q.new_work(suite);disk=ui.q.sparse_disk(work/'owned.img',2*1024**3)
 report=dict(passed=False,baseline=args.baseline,stage='M12.18 baseline' if args.baseline else f'M14.{args.stage}',build_id=meta['build_id'],iso_sha256=actual_hash,physical=list(resolution),configured_guest_mib=ram,owned_fixture=work.name,checks=[])
 try:
  if args.firmware=='bios':report['firmware']='bios'
  if args.media=='usb':report.update(media='usb',usb_sha256=usb_hash)
  with ui.guest(work/'install',disk,resolution=resolution,ram=ram,firmware=args.firmware,media=args.media)as g:
   if args.media=='usb':
    if '-cdrom' in g.args or not any(arg.startswith('usb-storage,bus=xhci.0,drive=engineusb') for arg in g.args):
     raise AssertionError('The raw installer image must be attached over xHCI without optical media')
    devices=g.qmp('query-block')
    if not any(device.get('device')=='engineusb' and device.get('inserted') for device in devices):
     raise AssertionError('QEMU did not report the USB backing device')
    report['raw_installer_attached_over_xhci']=True
   ptr=ui.Pointer(g);ptr.drain();shot(g,out,'welcome');wizard(g,ptr,2);wizard(g,ptr,scale)
   for action in (2,100,2,2,2):wizard(g,ptr,action)
   shot(g,out,'review');at=wizard(g,ptr,2);g.wait('M6_INSTALL_PASS',at,240);at=wizard(g,ptr,84);g.wait('M7_DESKTOP_READY',at,180);ptr=ui.Pointer(g);ptr.drain();key(g,'esc');shot(g,out,'desktop',True)
   report['scale_units']=ui.integer(g,'scale73',True)
   if report['scale_units']!={'ordinary':2,'compact':2,'1024':2,'150':3,'4k':4}[args.profile]:
    raise AssertionError('Unexpected desktop scale')
   pages_before=struct.unpack('<4Q',ui.memory(g,ui.symbol('stats',32,True)[0],32))[0]
   ptr.desktop(0,True);ptr.desktop(42004,True);key(g,'ctrl','a')
   for c in 'settings':key(g,c)
   key(g,'ret');shot(g,out,'settings',True)
   report['resources']=dict(managed_stats=list(struct.unpack('<4Q',ui.memory(g,ui.symbol('stats',32,True)[0],32))),framebuffer_bytes=struct.unpack_from('<I',ui.physical_boot(g,True),136)[0]*struct.unpack_from('<I',ui.physical_boot(g,True),148)[0])
   key(g,'alt','f4');ptr.drain();pages_after=struct.unpack('<4Q',ui.memory(g,ui.symbol('stats',32,True)[0],32))[0];report['resources']['retained_task_delta_pages']=pages_after-pages_before
   if pages_after!=pages_before:raise AssertionError((pages_before,pages_after))
   idle=[]
   for attempt in range(20):
    ptr.drain();before=int.from_bytes(ui.memory(g,ui.symbol('paints',8,True)[0],8),'little');time.sleep(.5);after=int.from_bytes(ui.memory(g,ui.symbol('paints',8,True)[0],8),'little');halted=g.qmp('human-monitor-command',{'command-line':'info registers -a'}).count('HLT=1');idle.append(dict(before=before,after=after,halted=halted))
    if len(idle)>=3 and all(r['before']==r['after'] and r['halted']==2 for r in idle[-3:]):break
   report['idle_observations']=idle
   if len(idle)<3 or not all(r['before']==r['after'] and r['halted']==2 for r in idle[-3:]):
    raise AssertionError(idle)
   report['checks'].append('Actual reference-size installation, restart with installer media retained, ordinary keyboard Settings launch, native physical captures and stable idle halt pass')
   (out/'install.log').write_text(g.log(),encoding='utf-8')
  for n in (1,2):
   boot=ui.guest(work/('disk-only-'+str(n)),disk,resolution=resolution,ram=ram,firmware=args.firmware,media='installed',ready='M7_DESKTOP_READY')
   ui.s.normal_boot(boot,work/'install/vars.fd' if args.firmware=='uefi' else None)
   with boot as g:
    if args.media=='usb' and ('-cdrom' in g.args or any('drive=engineusb' in arg for arg in g.args)):
     raise AssertionError('Installer media still attached to disk-only boot')
    g.wait('M7_DESKTOP_READY build='+meta['build_id'])
    ui.Pointer(g).drain()
    shot(g,out,'disk-only-'+str(n),True)
    (out/('disk-only-'+str(n)+'.log')).write_text(g.log(),encoding='utf-8')
  if args.media=='usb' and ui.q.digest(usb)!=usb_hash:
   raise AssertionError('The original USB image changed during the probe')
  report['checks'].append('Two independent installer-media-free startups use ordinary firmware discovery');report['passed']=True
 except Exception:report['error']=ui.q.clean(traceback.format_exc());raise
 finally:(out/'results.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8');print(json.dumps(report,indent=2),flush=True)
if __name__=='__main__':main()
