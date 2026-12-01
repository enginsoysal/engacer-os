"""Replay the unchanged original EXE lifecycle on the selected M14 candidate."""
import argparse
from pathlib import Path
import sys

import replay8

parser = argparse.ArgumentParser(add_help=False)
parser.add_argument("--stage", type=int, choices=(10, 12), default=10)
parser.add_argument("--verify-removal-recovery", action="store_true")
args, remaining = parser.parse_known_args()
sys.argv[1:] = remaining
stage = args.stage
if args.verify_removal_recovery and stage != 12:
    parser.error("--verify-removal-recovery requires stage 12")
observer = Path(__file__).with_name("exe148_chain_native.py")
replay8.REPLACEMENTS += [("EngacerOS-M14STAGE8", f"EngacerOS-M14STAGE{stage}"),
                         ("m14stage8", f"m14stage{stage}")]
source = observer.read_text(encoding="utf-8").replace("stage8", f"stage{stage}")
if not any(arg.split("=", 1)[0] == "--operation-timeout" for arg in remaining):
    sys.argv.extend(("--operation-timeout", "600"))
source = source.replace("m148-ordinary-exe-chain", f"m14{stage}-ordinary-exe-chain")
if stage == 12:
    marker = "   mounted=StoppedDisk(disk,library())\n   try:\n    if not removing:"
    assert source.count(marker) == 1
    generation_check = """
   owner_hash=hashlib.sha256(b'/Users/Owner').hexdigest()[:32]
   receipt_path='/Data/Windows/'+owner_hash+'/EXE/'+PRODUCT.rsplit('/',1)[1]+'.bin'
   receipt=ui.s.s.document(disk,receipt_path)
   if cycle==0:first_receipt=receipt
   generation=int.from_bytes(receipt[2424:2432],'little')
   assert generation>0
   report['cycles'][-1]['installation_generation']=generation
   if cycle==1:assert generation==report['cycles'][0]['installation_generation']
   if cycle==2:assert generation>report['cycles'][0]['installation_generation']
"""
    if args.verify_removal_recovery:
        generation_check += """
   if cycle in (0,1):
    pending=bytearray(receipt)
    assert int.from_bytes(pending[16:20],'little')==(2 if cycle==0 else 4)
    pending[16:20]=(6 if cycle==0 else 3).to_bytes(4,'little')
    pending[56:88]=bytes(32)
    pending[56:88]=hashlib.sha256(pending).digest()
    mounted=StoppedDisk(disk,library())
    try:mounted.put(receipt_path,bytes(pending))
    finally:mounted.close()
    boot=ui.guest(work/('resume-exe-operation-'+str(cycle)),disk,media='installed',ready='M7_DESKTOP_READY',ram=128)
    ui.s.normal_boot(boot)
    with boot as g:
     p=ui.Pointer(g);p.drain();c.key(g,'esc');t.close_all(g,p);t.launch(g,p,'windows apps',19)
     before=f.entries(g)
     assert (PRODUCT in before)==(cycle==0)
     p.desktop(12208,True);p.desktop(12300,True);p.desktop(12310,True)
     assert set(f.entries(g))==set(before)
    assert ui.s.s.document(disk,receipt_path)==receipt
    if cycle==0:report['verified_installation_finalized_without_rerunning_exe']=True
    else:report['interrupted_removal_finalized_without_rerunning_exe']=True
"""
    source = source.replace(marker, generation_check + marker)
    marker = "  report['passed']=True"
    assert source.count(marker) == 1
    stale_check = """
  if len(report['cycles'])==3:
   mounted=StoppedDisk(disk,library())
   try:mounted.put(receipt_path,first_receipt)
   finally:mounted.close()
   boot=ui.guest(work/'stale-installation-receipt',disk,media='installed',ready='M7_DESKTOP_READY',ram=128)
   ui.s.normal_boot(boot)
   with boot as g:
    p=ui.Pointer(g);p.drain();c.key(g,'esc');t.close_all(g,p);t.launch(g,p,'windows apps',19)
    assert PRODUCT in f.entries(g)
    p.desktop(12208,True)
    assert not any(control[5]==12300 for control in f.controls(g))
   report['stale_generation_receipt_refused']=True
"""
    source = source.replace(marker, stale_check + marker)
exec(compile(source, str(observer), "exec"), {"__file__": __file__, "__name__": "__main__"})
