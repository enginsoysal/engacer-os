import hashlib,json,os,sys
from pathlib import Path
import replay7
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7","EngacerOS-M14STAGE13WDFPATH"),("m14stage7","m14stage13wdfpath")))
sys.meta_path.insert(0,replay7.ReplayLoader())
from window144_native import ROOT,StoppedDisk,c,clone,library,t,task,ui
out=Path(__file__).parent
manifest=json.loads(ui.manifest_path12().read_bytes())
receipt=json.loads((ROOT/"build/m14-native/stage13wdfpath/compact/results.json").read_bytes())
iso=ROOT/"dist/EngacerOS-M14STAGE13WDFPATH.iso"
if (not receipt["passed"] or receipt["build_id"]!=manifest["build_id"]
    or receipt["iso_sha256"]!=hashlib.sha256(iso.read_bytes()).hexdigest()):
    raise SystemExit("Media is outside audit provenance")
base=Path(os.environ["LOCALAPPDATA"])/"EngineOS/Tests/M6/m141-stage13wdfpath-compact"/receipt["owned_fixture"]/"owned.img"
work,disk,_=clone(ui,base,"m1413-wdf-path")
def boot(name):
    vm=ui.guest(work/name,disk,media="installed",ready="M7_DESKTOP_READY",ram=128)
    ui.s.normal_boot(vm)
    return vm
def desktop(guest):
    guest.wait("M7_DESKTOP_READY build="+receipt["build_id"])
    pointer=ui.Pointer(guest);pointer.drain();c.key(guest,"esc");t.close_all(guest,pointer)
    t.launch(guest,pointer,"windows apps",19)
    return pointer
with boot("install-product") as g:
    p=desktop(g);p.desktop(12001,True);task(g,p,12003)
product="/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"
volume=StoppedDisk(disk,library())
try:
    volume.put(product+"/7zFM.exe",(out/"FeatureNotify.exe").read_bytes())
    volume.put(product+"/FeatureNotify.sys",(out/"FeatureNotify.sys").read_bytes())
finally:
    volume.close()
with boot("feature-notification") as g:
    p=desktop(g)
    try:
        log=task(g,p,12100)
    finally:
        (out/"wdf-path-serial.log").write_text(g.log(),encoding="utf-8")
    lines=log.splitlines()
    if "M1413_WDF_OWNED_PATH_PASS" not in lines:
        raise AssertionError(log)
report=dict(build_id=manifest["build_id"],iso_sha256=receipt["iso_sha256"],source_commit=manifest["source_commit"],seed=762119,
            caller_sha256=hashlib.sha256((out/"FeatureNotify.exe").read_bytes()).hexdigest(),
            driver_sha256=hashlib.sha256((out/"FeatureNotify.sys").read_bytes()).hexdigest(),
            output=log,scope="Native WDF bind, create and unbind against independent copies of the counted private service path, with bad path and bad buffer rejection")
(out/"wdf-path-native.json").write_text(json.dumps(report,indent=2))
print(json.dumps(report,ensure_ascii=True))
