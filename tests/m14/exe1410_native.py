"""Replay the unchanged original EXE lifecycle on the selected M14 candidate."""
import argparse
from pathlib import Path
import sys

import replay8

parser = argparse.ArgumentParser(add_help=False)
parser.add_argument("--stage", type=int, choices=(10, 12), default=10)
args, remaining = parser.parse_known_args()
sys.argv[1:] = remaining
stage = args.stage
observer = Path(__file__).with_name("exe148_chain_native.py")
replay8.REPLACEMENTS += [("EngacerOS-M14STAGE8", f"EngacerOS-M14STAGE{stage}"),
                         ("m14stage8", f"m14stage{stage}")]
source = observer.read_text(encoding="utf-8").replace("stage8", f"stage{stage}")
# The EXE observer timed out while parallel guests ran and registry writes continued.
# Run this observer alone and leave time for its original completion marker.
assert source.count("predicate,seconds=240)") == 1
source = source.replace("predicate,seconds=240)", "predicate,seconds=600)")
source = source.replace("m148-ordinary-exe-chain", f"m14{stage}-ordinary-exe-chain")
if stage == 12:
    marker = "   mounted=StoppedDisk(disk,library())\n   try:\n    if not removing:"
    assert source.count(marker) == 1
    generation_check = """
   owner_hash=hashlib.sha256(b'/Users/Owner').hexdigest()[:32]
   receipt=ui.s.s.document(disk,'/Data/Windows/'+owner_hash+'/EXE/'+PRODUCT.rsplit('/',1)[1]+'.bin')
   generation=int.from_bytes(receipt[2424:2432],'little')
   assert generation>0
   report['cycles'][-1]['installation_generation']=generation
   if cycle==1:assert generation==report['cycles'][0]['installation_generation']
   if cycle==2:assert generation>report['cycles'][0]['installation_generation']
"""
    source = source.replace(marker, generation_check + marker)
exec(compile(source, str(observer), "exec"), {"__file__": __file__, "__name__": "__main__"})
