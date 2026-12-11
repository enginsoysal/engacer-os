import hashlib, json, os, re, sys
from pathlib import Path
import replay7
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7","EngacerOS-M14STAGE13WDFKEY"),("m14stage7","m14stage13wdfkey")))
sys.meta_path.insert(0,replay7.ReplayLoader())
from window144_native import ROOT,StoppedDisk,c,clone,library,t,task,ui,output
out=Path(__file__).parent
manifest=json.loads(ui.manifest_path12().read_bytes())
receipt=json.loads((ROOT/"build/m14-native/stage13wdfkey/compact/results.json").read_bytes())
iso=ROOT/"dist/EngacerOS-M14STAGE13WDFKEY.iso"
if (not receipt["passed"] or receipt["build_id"]!=manifest["build_id"]
    or receipt["iso_sha256"]!=hashlib.sha256(iso.read_bytes()).hexdigest()):
    raise SystemExit("Media is outside audit provenance")
base=Path(os.environ["LOCALAPPDATA"])/"EngineOS/Tests/M6/m141-stage13wdfkey-compact"/receipt["owned_fixture"]/"owned.img"
work,disk,_=clone(ui,base,"m1413-wdf-subkey")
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
logs={}
for name,marker in (("seed","REGISTRY_SEEDED"),("reboot","REGISTRY_PERSISTED")):
    with boot("hardware-registry-"+name,usb=True) as g:
        p=desktop(g)
        try:
            log=task(g,p,12100)
            if marker not in log.splitlines() or "M1413_WDF_SUBKEY_PASS" not in log.splitlines():
                raise AssertionError(log)
            logs[name]=log
        finally:
            (out/(name+"-serial.log")).write_text(g.log(),encoding="utf-8")
report=dict(build_id=manifest["build_id"],iso_sha256=receipt["iso_sha256"],source_commit=manifest["source_commit"],
            caller_sha256=hashlib.sha256((out/"Kmdf.exe").read_bytes()).hexdigest(),
            driver_sha256=hashlib.sha256((out/"Kmdf.sys").read_bytes()).hexdigest(),
            output=logs,scope="Native existing relative child keys, independently persisted values, parent capability limits, absolute/missing path and stale handle rejection")
(out/"subkey-native.json").write_text(json.dumps(report,indent=2))
print(json.dumps(report,ensure_ascii=True))
