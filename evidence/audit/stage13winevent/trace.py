import hashlib, json, os, re, sys
from pathlib import Path
import replay7
revision=os.environ.get("ENGACER_WINUSB_PROBE_REVISION","stage13hidnar")
with_crt=os.environ.get("ENGACER_WINUSB_PROBE_UCRT")=="1"
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7","EngacerOS-M14"+revision.upper()),("m14stage7","m14"+revision)))
sys.meta_path.insert(0,replay7.ReplayLoader())
from window144_native import ROOT,StoppedDisk,c,clone,library,t,task,ui,output
out=Path(__file__).parent
manifest=json.loads(ui.manifest_path12().read_bytes())
receipt=json.loads((ROOT/"build/m14-native"/revision/"compact/results.json").read_bytes())
iso=ROOT/"dist"/("EngacerOS-M14"+revision.upper()+".iso")
if (not receipt["passed"] or receipt["build_id"]!=manifest["build_id"]
    or receipt["iso_sha256"]!=hashlib.sha256(iso.read_bytes()).hexdigest()):
    raise SystemExit("Media is outside audit provenance")
base=Path(os.environ["LOCALAPPDATA"])/("EngineOS/Tests/M6/m141-"+revision+"-compact")/receipt["owned_fixture"]/"owned.img"
work,disk,_=clone(ui,base,"m1413-winusb-init-negative")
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
    original=Path(os.environ["SystemRoot"])/"System32/winusb.dll"
    original_bytes=original.read_bytes()
    volume.put("/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}/winusb.dll",original_bytes)
    crt_sha256=None
    if with_crt:
        crt=(original.parent/"ucrtbase.dll").read_bytes()
        crt_sha256=hashlib.sha256(crt).hexdigest()
        volume.put("/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}/ucrtbase.dll",crt)
finally:
    volume.close()
with boot("winusb-dll") as g:
    p=desktop(g)
    marker=len(g.log())
    try:
        log=task(g,p,12100)
    except AssertionError as error:
        log=str(error)
    finally:
        serial=g.log()[marker:]
        (out/"winusb-init-trace-serial.log").write_text(g.log(),encoding="utf-8")
fault=re.search(r"M8_PROCESS_FAULT vector=(0x[0-9a-f]+) rip=(0x[0-9a-f]+) address=(0x[0-9a-f]+)",serial,re.I)
status=None
results=dict(re.findall(r"^WINUSB_INIT_([IAS])=([0-9a-f]{8})$",log,re.I|re.M))
if set(results)!={"I","A","S"} or any(int(v,16)==0 for v in results.values()):
    raise AssertionError(log)
diagnostic=next((line for line in log.splitlines() if line.startswith("Engacer OS: ")),None)
if "Mapped PE image: winusb.dll" not in log:
    raise AssertionError(log)
if revision!="stage13hidnar" and "Unsupported import: api-ms-win-core-io-l1-1-0.dll!" in log:
    raise AssertionError(log)
if fault or diagnostic:
    raise AssertionError(log)
report=dict(build_id=manifest["build_id"],iso_sha256=receipt["iso_sha256"],source_commit=manifest["source_commit"],
            caller_sha256=hashlib.sha256((out/"Kmdf.exe").read_bytes()).hexdigest(),
            original_sha256=hashlib.sha256(original_bytes).hexdigest(), crt_sha256=crt_sha256,
            output=log, init_errors=results, status=("0x"+status[1] if status else None),
            runtime_diagnostic=diagnostic,
            process_fault=(dict(zip(("vector","rip","address"),fault.groups())) if fault else None),
            scope="Original x64 WinUSB user DLL initialization rejection on installed QEMU system")
(out/("winusb-init-trace-"+revision+("-ucrt" if with_crt else "")+".json")).write_text(json.dumps(report,indent=2))
print(json.dumps(report,ensure_ascii=True))
