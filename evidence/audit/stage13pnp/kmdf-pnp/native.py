import hashlib, json, os, re, sys
from pathlib import Path
import replay7
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7","EngacerOS-M14STAGE13PNP"),("m14stage7","m14stage13pnp")))
sys.meta_path.insert(0,replay7.ReplayLoader())
from window144_native import ROOT,StoppedDisk,c,clone,library,t,task,ui,output
out=Path(__file__).parent
manifest=json.loads(ui.manifest_path12().read_bytes())
receipt=json.loads((ROOT/"build/m14-native/stage13pnp/compact/results.json").read_bytes())
iso=ROOT/"dist/EngacerOS-M14STAGE13PNP.iso"
if (not receipt["passed"] or receipt["build_id"]!=manifest["build_id"]
    or receipt["iso_sha256"]!=hashlib.sha256(iso.read_bytes()).hexdigest()):
    raise SystemExit("Media is outside audit provenance")
base=Path(os.environ["LOCALAPPDATA"])/"EngineOS/Tests/M6/m141-stage13pnp-compact"/receipt["owned_fixture"]/"owned.img"
work,disk,_=clone(ui,base,"m1413-wdf-pnp")
def boot(name,usb=False):
    extra=["-cpu","max,x2apic=off,rdrand=on","-chardev","null,id=owner-usb","-device","usb-serial,bus=xhci.0,id=claimed,chardev=owner-usb,always-plugged=on"] if usb else None
    vm=ui.guest(work/name,disk,media="installed",ready="M7_DESKTOP_READY",ram=128,extra=extra)
    ui.s.normal_boot(vm)
    return vm
def desktop(g):
    g.wait("M7_DESKTOP_READY build="+receipt["build_id"])
    pointer=ui.Pointer(g);pointer.drain();c.key(g,"esc");t.close_all(g,pointer)
    t.launch(g,pointer,"windows apps",19)
    return pointer
with boot("install-product") as g:
    p=desktop(g);p.desktop(12001,True);task(g,p,12003)
volume=StoppedDisk(disk,library())
try:
    volume.put("/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}/7zFM.exe",
               (out/"Kmdf.exe").read_bytes())
    volume.put("/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}/Kmdf.sys",(out/"Kmdf.sys").read_bytes())
finally:
    volume.close()
with boot("pnp-lifecycle",usb=True) as g:
    p=desktop(g)
    try:
        log=task(g,p,12100)
        expected=[
            "PNP mode=0 events=12345678",
            "PNP mode=1 events=17",
            "PNP mode=2 events=127",
            "PNP mode=3 events=0",
            "M1413_WDF_PNP_PASS",
        ]
        if [line for line in log.splitlines() if line.startswith(("PNP ","M1413_WDF_PNP_PASS"))]!=expected:
            raise AssertionError(log)
    finally:
        (out/"pnp-serial.log").write_text(g.log(),encoding="utf-8")
report=dict(build_id=manifest["build_id"],iso_sha256=receipt["iso_sha256"],source_commit=manifest["source_commit"],
            caller_sha256=hashlib.sha256((out/"Kmdf.exe").read_bytes()).hexdigest(),
            driver_sha256=hashlib.sha256((out/"Kmdf.sys").read_bytes()).hexdigest(),
            output=log,scope="Native KMDF PnP callbacks across real owned USB activation, failed PrepareHardware, failed D0 entry and malformed callback table")
(out/"pnp-native.json").write_text(json.dumps(report,indent=2))
print(json.dumps(report,ensure_ascii=True))
