import hashlib, json, os, re, sys
from pathlib import Path
import shutil, subprocess
import replay7
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7","EngacerOS-M14STAGE13HIDWPP"),("m14stage7","m14stage13hidwpp")))
sys.meta_path.insert(0,replay7.ReplayLoader())
from window144_native import ROOT,StoppedDisk,c,clone,library,t,task,ui,output
out=Path(__file__).parent
def command(args):
    result=subprocess.run([str(value) for value in args],capture_output=True,text=True)
    if result.returncode:
        raise RuntimeError(result.stdout+result.stderr)
def build_caller():
    tools={name:shutil.which(name) for name in ("clang","lld-link")}
    if not all(tools.values()):raise RuntimeError("clang and lld-link are required to rebuild the HID diagnostic caller")
    for dll, symbols in (("kernel32",("ExitProcess","GetStdHandle","WriteFile")),
                         ("engacerdriver",("EngacerDriverControlExW",))):
        definition=out/(dll+".def")
        definition.write_text("LIBRARY "+dll+".dll\nEXPORTS\n"+"\n".join(symbols)+"\n",encoding="ascii")
        command((tools["lld-link"],"/lib","/machine:x64","/def:"+str(definition),"/out:"+str(out/(dll+".lib"))))
    command((tools["clang"],"--target=x86_64-pc-windows-msvc","-O2","-Wall","-Wextra","-Werror",
             "-ffreestanding","-fno-builtin","-fno-stack-protector","-I",ROOT/"include","-c",
             out/"caller.c","-o",out/"caller.obj"))
    command((tools["lld-link"],"/nodefaultlib","/timestamp:0","/subsystem:console","/entry:entry",
             "/dynamicbase","/fixed:no","/out:"+str(out/"Kmdf.exe"),out/"caller.obj",
             out/"kernel32.lib",out/"engacerdriver.lib"))
build_caller()
manifest=json.loads(ui.manifest_path12().read_bytes())
receipt=json.loads((ROOT/"build/m14-native/stage13hidwpp/compact/results.json").read_bytes())
iso=ROOT/"dist/EngacerOS-M14STAGE13HIDWPP.iso"
if (not receipt["passed"] or receipt["build_id"]!=manifest["build_id"]
    or receipt["iso_sha256"]!=hashlib.sha256(iso.read_bytes()).hexdigest()):
    raise SystemExit("Media is outside audit provenance")
base=Path(os.environ["LOCALAPPDATA"])/"EngineOS/Tests/M6/m141-stage13hidwpp-compact"/receipt["owned_fixture"]/"owned.img"
work,disk,_=clone(ui,base,"m1413-hidclass-wpp")
def boot(name,usb=False):
    extra=["-cpu","max,x2apic=off,rdrand=on","-chardev","null,id=owner-usb","-device","usb-serial,bus=xhci.0,id=claimed,chardev=owner-usb,always-plugged=on"] if usb else ["-cpu","max,x2apic=off,rdrand=on"]
    if name=="hidclass-entry":
        extra += ["-d","in_asm,exec,nochain","-dfilter","0x110000000+0x200000","-D",str(out/"driver-execution.log")]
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
    original=Path(os.environ["SystemRoot"])/"System32/drivers/hidclass.sys"
    original_bytes=original.read_bytes()
    dependencies={name: original.with_name(name).read_bytes() for name in ("wmilib.sys","hidparse.sys")}
    for name,payload in dependencies.items():
        volume.put("/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}/"+name,payload)
    volume.put("/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}/hidclass.sys",original_bytes)
finally:
    volume.close()
with boot("hidclass-entry") as g:
    p=desktop(g)
    marker=len(g.log())
    try:
        log=task(g,p,12100)
    except AssertionError as error:
        log=str(error)
    finally:
        serial=g.log()[marker:]
        (out/"hidclass-trace-serial.log").write_text(g.log(),encoding="utf-8")
fault=re.search(r"M8_PROCESS_FAULT vector=(0x[0-9a-f]+) rip=(0x[0-9a-f]+) address=(0x[0-9a-f]+)",serial,re.I)
status=re.search(r"^HIDCLASS_CONTROL_STATUS=([0-9a-f]{8})$",log,re.I|re.M)
diagnostic=next((line for line in log.splitlines() if line.startswith("Engacer OS: ")),None)
if not (fault or status or diagnostic or "Unsupported import:" in log):
    raise AssertionError(log)
trace=(out/"driver-execution.log").read_text(encoding="utf-8",errors="replace")
entry_calls=all(fragment in trace for fragment in (
    "0x11006502b:  e8 cc 30 ff ff           callq    0x1100580fc",
    "0x1100580fc:  33 c0                    xorl     %eax, %eax",
    "0x1100580fe:  c3                       retq"))
if not status or status[1].lower()!="c00000bb" or not entry_calls:
    raise AssertionError("Expected successful original DriverEntry followed by unsupported generic IOCTL; "+log)
report=dict(build_id=manifest["build_id"],iso_sha256=receipt["iso_sha256"],source_commit=manifest["source_commit"],
            caller_sha256=hashlib.sha256((out/"Kmdf.exe").read_bytes()).hexdigest(),
            dependencies_sha256={name:hashlib.sha256(payload).hexdigest() for name,payload in dependencies.items()}, original_sha256=hashlib.sha256(original_bytes).hexdigest(),
            output=log, reported_status_label="HIDCLASS_CONTROL_STATUS",
            reported_status_semantics="EngacerDriverControlExW result for test IOCTL 0x80002000",
            driver_entry_status="0x00000000",driver_entry_instruction_trace="driver-execution.log",
            device_control_status="0x"+status[1],
            hid_device_enumeration_verified=False,hid_report_io_verified=False,
            runtime_diagnostic=diagnostic,
            process_fault=(dict(zip(("vector","rip","address"),fault.groups())) if fault else None),
            scope="Original x64 HIDCLASS DriverEntry executes successfully on installed QEMU; the generic test IOCTL is unsupported. HID PnP and report I/O are unverified.")
(out/"hidclass-trace.json").write_text(json.dumps(report,indent=2))
print(json.dumps(report,ensure_ascii=True))
