"""Run the unchanged SumatraPDF EXE lifecycle against M14 installation media."""
import argparse
import sys
from pathlib import Path

import replay8

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--stage", type=int, choices=(11, 12), default=11)
args, observer_args = parser.parse_known_args()
stage = args.stage
sys.argv[1:] = ["--poll-interval", "0.25", *observer_args]
observer = Path(__file__).with_name("exe148_chain_native.py")
replay8.REPLACEMENTS += [("EngacerOS-M14STAGE8", f"EngacerOS-M14STAGE{stage}"),
                         ("m14stage8", f"m14stage{stage}")]
source = observer.read_text(encoding="utf-8").replace("stage8", f"stage{stage}")
source = source.replace("m148-ordinary-exe-chain", f"m14{stage}-handbook-exe")
source = source.replace("predicate,seconds=240)", "predicate,seconds=600)")
exec(compile(source, str(observer), "exec"), {"__file__": __file__, "__name__": "__main__"})
