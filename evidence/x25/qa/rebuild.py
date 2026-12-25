"""Optional Windows reproducibility check. Python 3.12 x64, LLVM and 7-Zip."""
import sys,tempfile
from pathlib import Path
from fixtures import build,run
from verify import fixtures,w,sha,need
import subprocess
seven=sys.argv[1] if len(sys.argv)>1 else "C:/Program Files/7-Zip/7z.exe"
with tempfile.TemporaryDirectory() as name:
    tmp=Path(name)
    for case,meta in fixtures.items():
        dest=tmp/case
        run(seven,"x","-y",w/"inputs"/case/"orbit.msi","-o"+str(dest),stdout=subprocess.DEVNULL)
        run(seven,"x","-y",dest/"PayloadCab","-o"+str(dest/"extracted"),stdout=subprocess.DEVNULL)
        for i,exe in enumerate(["parent.exe","worker.exe","wheel.dll","orbit.dll","wide.dll","reject.dll"]):
            build(tmp,tmp/exe,i,meta["seed"])
            b=(tmp/exe).read_bytes()
            need(b==(dest/"extracted"/("Payload"+str(i))).read_bytes()==(w/"inputs"/case/(exe+".bin")).read_bytes(),"binary mismatch "+exe)
            need(sha(b)==meta["files"][exe],"hash mismatch "+exe)
            print(case,exe,sha(b))


