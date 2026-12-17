"""Independent Windows Installer check of the authored test properties. No installation."""
import ctypes as c
import json
from pathlib import Path
import sys

out=Path(sys.argv[1]).resolve()
seed=json.loads((out/"inputs.json").read_text(encoding="utf-8-sig"))["seed"]
msi=c.windll.msi
result={}
for case in ("include","exclude"):
    h=c.c_uint()
    if msi.MsiOpenPackageExW(str(out/(case+".msi")),1,c.byref(h)):
        raise RuntimeError("open")
    try:
        log=[]
        for action,prop,expected in [("InitValue","FLAG","1"),("ClearValue","FLAG",""),("AppendValue","RESULT",seed+"x")]:
            value=c.create_unicode_buffer(256)
            length=c.c_uint(256)
            if (msi.MsiDoActionW(h,action) or msi.MsiGetPropertyW(h,prop,value,c.byref(length))
                    or value.value!=expected):
                raise RuntimeError((action,value.value))
            log.append([action,prop,value.value])
        selected=msi.MsiEvaluateConditionW(h,'RESULT = "'+seed+('x' if case=="include" else 'xx')+'"')
        if selected!=int(case=="include") or msi.MsiEvaluateConditionW(h,"FLAG")!=0:
            raise RuntimeError("condition")
        result[case]=dict(steps=log,help_selected=selected)
    finally:
        msi.MsiCloseHandle(h)
(out/"oracle.json").write_bytes((json.dumps(result,indent=2)+"\n").encode())
