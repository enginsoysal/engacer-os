"""Run the unchanged SumatraPDF EXE lifecycle against the M14.11 release."""
from pathlib import Path

import replay8

observer = Path(__file__).with_name("exe148_chain_native.py")
replay8.REPLACEMENTS += [("EngacerOS-M14STAGE8", "EngacerOS-M14STAGE11"),
                         ("m14stage8", "m14stage11")]
source = observer.read_text(encoding="utf-8").replace("stage8", "stage11")
source = source.replace("m148-ordinary-exe-chain", "m1411-handbook-exe")
source = source.replace("predicate,seconds=240)", "predicate,seconds=600)")
exec(compile(source, str(observer), "exec"), {"__file__": __file__, "__name__": "__main__"})
