import hashlib, json, os, re, sys, time
from pathlib import Path
import replay7
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7","EngacerOS-M14STAGE13HIDEXTM"),("m14stage7","m14stage13hidextm")))
sys.meta_path.insert(0,replay7.ReplayLoader())
from window144_native import ROOT,StoppedDisk,c,clone,library,t,task,ui,output
out=Path(__file__).parent
manifest=json.loads(ui.manifest_path12().read_bytes())
receipt=json.loads((ROOT/"build/m14-native/stage13hidextm/compact/results.json").read_bytes())
iso=ROOT/"dist/EngacerOS-M14STAGE13HIDEXTM.iso"
if (not receipt["passed"] or receipt["build_id"]!=manifest["build_id"]
    or receipt["iso_sha256"]!=hashlib.sha256(iso.read_bytes()).hexdigest()):
    raise SystemExit("Media is outside audit provenance")
base=Path(os.environ["LOCALAPPDATA"])/"EngineOS/Tests/M6/m141-stage13hidextm-compact"/receipt["owned_fixture"]/"owned.img"
work,disk,_=clone(ui,base,"m1413-hidextm-fixture")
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
volume=StoppedDisk(disk,library())
try:
    volume.put("/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}/7zFM.exe",
               (out/"Kmdf.exe").read_bytes())
    original=out/"fixture.sys"
    original_bytes=original.read_bytes()
    volume.put("/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}/fixture.sys",original_bytes)
finally:
    volume.close()
armed_at=None
before_input=None
def observe(g):
    global armed_at,before_input
    live=ui.memory(g,ui.symbol("info8",installed=True)[0]+496,2048)
    if b"EXEC_TIMER_ARMED" not in live:
        return
    now=time.monotonic()
    if armed_at is None:
        armed_at=now
    if before_input is None and now-armed_at>=0.35:
        before_input=b"EXEC_TIMER_CALLBACK" in live
        c.key(g,"esc")

with boot("wdm-executive-timer") as g:
    p=desktop(g)
    marker=len(g.log())
    try:
        log=task(g,p,12100,timeout=40,observe=observe)
    except AssertionError as error:
        log=str(error)
    finally:
        serial=g.log()[marker:]
        (out/"hidclass-trace-serial.log").write_text(g.log(),encoding="utf-8")
fault=re.search(r"M8_PROCESS_FAULT vector=(0x[0-9a-f]+) rip=(0x[0-9a-f]+) address=(0x[0-9a-f]+)",serial,re.I)
status=re.search(r"^WDM_DEVICE_TEST_STATU=([0-9a-f]{8})$",log,re.I|re.M)
diagnostic=next((line for line in log.splitlines() if line.startswith("Engacer OS: ")),None)
if fault or diagnostic or not status or status[1] != "00000000" or "EXEC_TIMER_VERIFY 0" not in log:
    raise AssertionError(log)
report=dict(build_id=manifest["build_id"],iso_sha256=receipt["iso_sha256"],source_commit=manifest["source_commit"],
            caller_sha256=hashlib.sha256((out/"Kmdf.exe").read_bytes()).hexdigest(),
            fixture_sha256=hashlib.sha256(original_bytes).hexdigest(),
            output=log, status=("0x"+status[1] if status else None),
            runtime_diagnostic=diagnostic,
            process_fault=(dict(zip(("vector","rip","address"),fault.groups())) if fault else None),
            callback_before_input=before_input, scope="Unlimited no-wake timer callback and external keyboard activity")
(out/"wdm-power-trace.json").write_text(json.dumps(report,indent=2))
print(json.dumps(report,ensure_ascii=True))












if (report["status"]!="0x00000000" or fault or diagnostic
    or "POWER_VERIFY 0" not in log.splitlines() or len(transitions)!=2):
    raise SystemExit(1)
