import hashlib,json,os,sys
from pathlib import Path
import replay7
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7","EngacerOS-M14STAGE13COOKIE"),("m14stage7","m14stage13cookie")))
sys.meta_path.insert(0,replay7.ReplayLoader())
from window144_native import ROOT,StoppedDisk,c,clone,library,t,task,ui
out=Path(__file__).parent
manifest=json.loads(ui.manifest_path12().read_bytes())
receipt=json.loads((ROOT/"build/m14-native/stage13cookie/compact/results.json").read_bytes())
iso=ROOT/"dist/EngacerOS-M14STAGE13COOKIE.iso"
if (not receipt["passed"] or receipt["build_id"]!=manifest["build_id"]
    or receipt["iso_sha256"]!=hashlib.sha256(iso.read_bytes()).hexdigest()):
    raise SystemExit("Media is outside audit provenance")
base=Path(os.environ["LOCALAPPDATA"])/"EngineOS/Tests/M6/m141-stage13cookie-compact"/receipt["owned_fixture"]/"owned.img"
work,disk,_=clone(ui,base,"m1413-pe-cookie")
def boot(name, cpu=None):
    vm=ui.guest(work/name,disk,media="installed",ready="M7_DESKTOP_READY",ram=128,extra=["-cpu",cpu] if cpu else None)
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
logs={}
for available,expected in [(True,"M1413_PE_COOKIE_PASS"),(False,"M1413_PE_COOKIE_NO_ENTROPY_PASS")]:
    mode="on" if available else "off"
    with boot("stack-cookie-"+mode,"max,x2apic=off,rdrand="+mode) as g:
        p=desktop(g)
        try:
            log=task(g,p,12100)
        finally:
            (out/("cookie-"+mode+"-serial.log")).write_text(g.log(),encoding="utf-8")
        if expected not in log.splitlines():
            raise AssertionError(log)
        logs[mode]=log
report=dict(build_id=manifest["build_id"],iso_sha256=receipt["iso_sha256"],source_commit=manifest["source_commit"],seed=762119,
            caller_sha256=hashlib.sha256((out/"FeatureNotify.exe").read_bytes()).hexdigest(),
            driver_sha256=hashlib.sha256((out/"FeatureNotify.sys").read_bytes()).hexdigest(),
            output=logs,scope="Native compiler-protected driver reads fresh nondefault 48-bit cookie on two independent mappings and rejects loading without entropy")
(out/"pe-cookie-native.json").write_text(json.dumps(report,indent=2))
print(json.dumps(report,ensure_ascii=True))
