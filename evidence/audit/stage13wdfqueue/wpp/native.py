import hashlib,json,os,sys
from pathlib import Path
import replay7
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7","EngacerOS-M14STAGE13WDFQUEUE"),("m14stage7","m14stage13wdfqueue")))
sys.meta_path.insert(0,replay7.ReplayLoader())
from window144_native import ROOT,StoppedDisk,c,clone,library,t,task,ui
out=Path(__file__).parent
manifest=json.loads(ui.manifest_path12().read_bytes())
receipt=json.loads((ROOT/"build/m14-native/stage13wdfqueue/compact/results.json").read_bytes())
iso=ROOT/"dist/EngacerOS-M14STAGE13WDFQUEUE.iso"
if (not receipt["passed"] or receipt["build_id"]!=manifest["build_id"]
    or receipt["iso_sha256"]!=hashlib.sha256(iso.read_bytes()).hexdigest()):
    raise SystemExit("Media is outside audit provenance")
base=Path(os.environ["LOCALAPPDATA"])/"EngineOS/Tests/M6/m141-stage13wdfqueue-compact"/receipt["owned_fixture"]/"owned.img"
work,disk,_=clone(ui,base,"m1413-wpp-queue-regression")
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
        (out/"wpp-serial.log").write_text(g.log(),encoding="utf-8")
    lines=log.splitlines()
    if "M1413_WPP_REPLAY_PASS" not in lines:
        raise AssertionError(log)
    candidates=[line for line in lines if line.startswith("WPP ")]
    expected=[]
    for i in range(4,20):
        payload=((0x87421147+i)&0xffffffff).to_bytes(4,"little").hex()
        field=i.to_bytes(4,"little").hex()
        expected.append(f"WPP 000000000000002a 0000000000000000 00000003 04 {100+i:04x} 0102030405060708090a0b0c0d0e0f10 {payload} {field}")
    if candidates!=expected:
        raise AssertionError((expected,candidates,log))
report=dict(build_id=manifest["build_id"],iso_sha256=receipt["iso_sha256"],source_commit=manifest["source_commit"],seed=762119,
            caller_sha256=hashlib.sha256((out/"FeatureNotify.exe").read_bytes()).hexdigest(),
            driver_sha256=hashlib.sha256((out/"FeatureNotify.sys").read_bytes()).hexdigest(),
            output=log,scope="Native x64 WPP producer and replay, ordered ring overwrite, exact binary fields, level filtering, invalid buffers, disabling and stale contexts")
(out/"wpp-native.json").write_text(json.dumps(report,indent=2))
print(json.dumps(report,ensure_ascii=True))
