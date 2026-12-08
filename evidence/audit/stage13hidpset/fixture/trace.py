import hashlib, json, os, re, sys
from pathlib import Path
import replay7
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7","EngacerOS-M14STAGE13HIDPSET"),("m14stage7","m14stage13hidpset")))
sys.meta_path.insert(0,replay7.ReplayLoader())
from window144_native import ROOT,StoppedDisk,c,clone,library,t,task,ui,output
out=Path(__file__).parent
manifest=json.loads(ui.manifest_path12().read_bytes())
receipt=json.loads((ROOT/"build/m14-native/stage13hidpset/compact/results.json").read_bytes())
iso=ROOT/"dist/EngacerOS-M14STAGE13HIDPSET.iso"
if (not receipt["passed"] or receipt["build_id"]!=manifest["build_id"]
    or receipt["iso_sha256"]!=hashlib.sha256(iso.read_bytes()).hexdigest()):
    raise SystemExit("Media is outside audit provenance")
base=Path(os.environ["LOCALAPPDATA"])/"EngineOS/Tests/M6/m141-stage13hidpset-compact"/receipt["owned_fixture"]/"owned.img"
work,disk,_=clone(ui,base,"m1413-hidpset-fixture")
def boot(name,usb=False):
    extra=["-cpu","max,x2apic=off,rdrand=on","-chardev","null,id=owner-usb","-device","usb-serial,bus=xhci.0,id=claimed,chardev=owner-usb,always-plugged=on"] if usb else None
    if usb:
        extra+=["-d","in_asm,exec,nochain","-dfilter","0x110020000+0x23000","-D",str(out/"driver-execution.log")]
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
reports=[]
app="/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}/"
fixture=(out/"fixture.sys").read_bytes()
for phase in (1,2):
    caller=(out/f"Kmdf-{phase}.exe").read_bytes()
    volume=StoppedDisk(disk,library())
    try:
        volume.put(app+"7zFM.exe",caller)
        if phase==1:
            volume.put(app+"fixture.sys",fixture)
    finally:
        volume.close()
    with boot(f"property-phase-{phase}",usb=True) as g:
        p=desktop(g)
        marker=len(g.log())
        try:
            log=task(g,p,12100)
        except AssertionError as error:
            log=str(error)
        finally:
            serial=g.log()[marker:]
            (out/f"property-phase-{phase}-serial.log").write_text(g.log(),encoding="utf-8")
    passed="WDM_DEVICE_TEST_STATU=00000000" in log.splitlines() and "M8_PROCESS_FAULT" not in serial
    reports.append(dict(phase=phase,passed=passed,output=log,caller_sha256=hashlib.sha256(caller).hexdigest()))
    if not passed:
        break
report=dict(build_id=manifest["build_id"],iso_sha256=receipt["iso_sha256"],source_commit=manifest["source_commit"],
    fixture_sha256=hashlib.sha256(fixture).hexdigest(),value=(out/"property-value.txt").read_text().strip(),
    scope="Owned physical USB device property copied to disk, read after disk-only reboot, then deleted",
    phases=reports,passed=len(reports)==2 and all(r["passed"] for r in reports))
(out/"wdm-device-property-trace.json").write_text(json.dumps(report,indent=2))
print(json.dumps(report,ensure_ascii=True))
if not report["passed"]:
    raise SystemExit(1)
