import hashlib, json, os, re, shutil, subprocess, sys
from pathlib import Path
import replay7
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7","EngacerOS-M14STAGE13HIDUSB"),("m14stage7","m14stage13hidusb")))
sys.meta_path.insert(0,replay7.ReplayLoader())
from window144_native import ROOT,StoppedDisk,c,clone,library,t,task,ui

out=Path(__file__).parent
def command(args):
    result=subprocess.run([str(value) for value in args],capture_output=True,text=True)
    if result.returncode:raise RuntimeError(result.stdout+result.stderr)
def build_caller():
    tools={name:shutil.which(name) for name in ("clang","lld-link")}
    if not all(tools.values()):raise RuntimeError("clang and lld-link are required")
    for dll,symbols in (("kernel32",("ExitProcess","GetStdHandle","WriteFile")),
                        ("engacerdriver",("EngacerDriverControlExW",))):
        definition=out/(dll+".def")
        definition.write_text("LIBRARY "+dll+".dll\nEXPORTS\n"+"\n".join(symbols)+"\n",encoding="ascii")
        command((tools["lld-link"],"/lib","/machine:x64","/def:"+str(definition),"/out:"+str(out/(dll+".lib"))))
    command((tools["clang"],"--target=x86_64-pc-windows-msvc","-O2","-Wall","-Wextra","-Werror",
             "-ffreestanding","-fno-builtin","-fno-stack-protector","-I",ROOT/"include","-c",
             out/"caller.c","-o",out/"caller.obj"))
    command((tools["lld-link"],"/nodefaultlib","/timestamp:0","/subsystem:console","/entry:entry",
             "/dynamicbase","/fixed:no","/out:"+str(out/"Caller.exe"),out/"caller.obj",
             out/"kernel32.lib",out/"engacerdriver.lib"))

build_caller()
manifest=json.loads(ui.manifest_path12().read_bytes())
receipt=json.loads((ROOT/"build/m14-native/stage13hidusb/compact/results.json").read_bytes())
iso=ROOT/"dist/EngacerOS-M14STAGE13HIDUSB.iso"
if not receipt["passed"] or receipt["build_id"]!=manifest["build_id"] or receipt["iso_sha256"]!=hashlib.sha256(iso.read_bytes()).hexdigest():
    raise SystemExit("The installed guest does not match the recorded ISO")
base=Path(os.environ["LOCALAPPDATA"])/"EngineOS/Tests/M6/m141-stage13hidusb-compact"/receipt["owned_fixture"]/"owned.img"
work,disk,_=clone(ui,base,"m1413-original-hidusb")
def boot(name):
    extra=["-cpu","max,x2apic=off,rdrand=on","-d","in_asm,exec,nochain","-dfilter","0x110000000+0x200000","-D",str(out/"driver-execution.log")]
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
product="/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}/"
volume=StoppedDisk(disk,library())
try:
    volume.put(product+"7zFM.exe",(out/"Caller.exe").read_bytes())
    originals={name:(Path(os.environ["SystemRoot"])/"System32/drivers"/name).read_bytes()
               for name in ("hidusb.sys","hidclass.sys","usbd.sys","wmilib.sys","hidparse.sys")}
    for name,payload in originals.items():volume.put(product+name,payload)
finally:volume.close()
with boot("original-hidusb") as g:
    p=desktop(g);marker=len(g.log())
    try:output=task(g,p,12100)
    except AssertionError as error:output=str(error)
    finally:
        (out/"hidusb-serial.log").write_text(g.log()[marker:],encoding="utf-8")
        serial=g.log()[marker:]
trace=(out/"driver-execution.log").read_text(encoding="utf-8",errors="replace") if (out/"driver-execution.log").exists() else ""
entry=re.search(r"^WDM DriverEntry hidusb\.sys status=0x([0-9a-f]{8})$",output,re.I|re.M)
control=re.search(r"^HIDUSB_CONTROL_STATUS=([0-9a-f]{8})$",output,re.I|re.M)
unresolved=re.search(r"Unsupported import: ([^\r\n]+)",output)
fault=re.search(r"M8_PROCESS_FAULT vector=(0x[0-9a-f]+) rip=(0x[0-9a-f]+) address=(0x[0-9a-f]+)",serial,re.I)
report=dict(build_id=receipt["build_id"],iso_sha256=receipt["iso_sha256"],source_commit=manifest["source_commit"],
            caller_sha256=hashlib.sha256((out/"Caller.exe").read_bytes()).hexdigest(),
            driver_sha256=hashlib.sha256(originals["hidusb.sys"]).hexdigest(),
            dependency_sha256={name:hashlib.sha256(originals[name]).hexdigest() for name in originals if name!="hidusb.sys"},
            output=output,driver_entry_status=("0x"+entry[1] if entry else None),
            control_status=("0x"+control[1] if control else None),unresolved_import=(unresolved[1] if unresolved else None),
            process_fault=(dict(zip(("vector","rip","address"),fault.groups())) if fault else None),
            hid_register_minidriver_resolved="Resolved app-private driver export: HIDCLASS.SYS!HidRegisterMinidriver" in output,
            qemu_driver_trace_sha256=hashlib.sha256(trace.encode("utf-8")).hexdigest(),
            hid_device_enumeration_verified=False,hid_report_io_verified=False)
(out/"hidusb-trace.json").write_text(json.dumps(report,indent=2),encoding="utf-8")
print(json.dumps(report,ensure_ascii=True))
if not entry or entry[1].lower()!="00000000" or unresolved or fault:
    raise SystemExit("Original HID USB mini-driver did not complete DriverEntry cleanly")
