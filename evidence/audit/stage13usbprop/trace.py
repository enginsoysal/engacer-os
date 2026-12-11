import hashlib, json, os, re, socket, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import replay7
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7","EngacerOS-M14STAGE13USBPROP"),("m14stage7","m14stage13usbprop")))
sys.meta_path.insert(0,replay7.ReplayLoader())
from window144_native import ROOT,StoppedDisk,c,clone,f,library,t,task,ui,output
out=Path(__file__).parent
manifest=json.loads(ui.manifest_path12().read_bytes())
receipt=json.loads((ROOT/"build/m14-native/stage13usbprop/compact/results.json").read_bytes())
iso=ROOT/"dist/EngacerOS-M14STAGE13USBPROP.iso"
if (not receipt["passed"] or receipt["build_id"]!=manifest["build_id"]
    or receipt["iso_sha256"]!=hashlib.sha256(iso.read_bytes()).hexdigest()):
    raise SystemExit("Media is outside audit provenance")
base=Path(os.environ["LOCALAPPDATA"])/"EngineOS/Tests/M6/m141-stage13usbprop-compact"/receipt["owned_fixture"]/"owned.img"
work,disk,_=clone(ui,base,"m1413-usbfile-discovery-msi")
def boot(name,usb=False,setup=False):
    extra=["-cpu","max,x2apic=off,rdrand=on","-chardev",f"socket,id=owner-usb,host=127.0.0.1,port={port}","-device","usb-serial,bus=xhci.0,id=claimed,chardev=owner-usb,always-plugged=on,serial=EOUSB13"] if usb else None
    if setup:
        extra=["-cpu","max,x2apic=off,rdrand=on","-chardev","null,id=owner-usb","-device","usb-serial,bus=xhci.0,id=claimed,chardev=owner-usb,always-plugged=on,serial=EOUSB13"]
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
               (out/"caller.exe").read_bytes())
    original=Path(os.environ["SystemRoot"])/"System32/drivers/winusb.sys"
    original_bytes=original.read_bytes()
    volume.put("/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}/winusb.sys",original_bytes)
    root="/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}/"
    modules={name:(Path(os.environ["SystemRoot"])/"System32"/name).read_bytes()
             for name in ("winusb.dll","ucrtbase.dll")}
    for name,payload in modules.items():
        volume.put(root+name,payload)
finally:
    volume.close()
def replace_caller(filename):
    volume=StoppedDisk(disk,library())
    try:
        volume.put(root+"7zFM.exe",(out/filename).read_bytes())
    finally:
        volume.close()
replace_caller("empty.exe")
with boot("usb-present-unregistered",setup=True) as g:
    p=desktop(g)
    empty=task(g,p,12100)
if "USB_DISCOVERY_EMPTY=00000000 00" not in empty:
    raise AssertionError(empty)
with boot("remove-unregistered-product") as g:
    p=desktop(g)
    p.desktop(12002,True); remove=task(g,p,12003)
volume=StoppedDisk(disk,library())
try:
    volume.put("/Users/Owner/Downloads/7z2606-x64.msi",(out/"registered.msi").read_bytes())
finally:
    volume.close()
with boot("install-with-usb-registration") as g:
    p=desktop(g)
    p.desktop(12013,True)
    assert c.flag(g,"picker12")==9
    p.desktop(54019,True)
    c.key(g,"ctrl","a")
    c.type_text(g,"/Users/Owner/Downloads")
    c.key(g,"ret")
    p.drain()
    row=55000+f.entries(g)["/Users/Owner/Downloads/7z2606-x64.msi"]["index"]
    for _ in range(128):
        if any(control[5]==row for control in f.controls(g)):
            p.desktop(row,True)
            p.desktop(54011,True)
            break
        p.desktop(54023,True)
    else:
        raise AssertionError("Package missing from installer picker")
    reviewed=task(g,p,12000)
    if "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" not in reviewed:
        raise AssertionError(reviewed)
    p.desktop(12001,True)
    installed=task(g,p,12003)
volume=StoppedDisk(disk,library())
try:
    volume.put(root+"winusb.sys",original_bytes)
    for name,payload in modules.items():
        volume.put(root+name,payload)
finally:
    volume.close()
replace_caller("caller.exe")
wire_out=bytes.fromhex("b25518a3000117")
wire_in=bytes.fromhex("640fc2980b")
def exchange(listener):
    listener.settimeout(60)
    peer,_=listener.accept()
    observed=bytearray()
    with peer:
        peer.settimeout(90)
        try:
            while len(observed)<len(wire_out):
                chunk=peer.recv(256)
                if not chunk:
                    break
                observed.extend(chunk)
            if observed==wire_out:
                peer.sendall(wire_in)
        except (TimeoutError, ConnectionError):
            pass
    return observed.hex()
with socket.socket() as listener, ThreadPoolExecutor(max_workers=1) as executor:
    listener.bind(("127.0.0.1",0))
    listener.listen(1)
    port=listener.getsockname()[1]
    peer=executor.submit(exchange,listener)
    with boot("winusb-entry",usb=True) as g:
        p=desktop(g)
        marker=len(g.log())
        try:
            log=task(g,p,12100)
        except AssertionError as error:
            log=str(error)
        finally:
            serial=g.log()[marker:]
            (out/"winusb-trace-serial.log").write_text(g.log(),encoding="utf-8")
    observed=peer.result()
fault=re.search(r"M8_PROCESS_FAULT vector=(0x[0-9a-f]+) rip=(0x[0-9a-f]+) address=(0x[0-9a-f]+)",serial,re.I)
status=re.search(r"^WINUSB_ENTRY_STATUS=([0-9a-f]{8}) 00$",log,re.I|re.M)
diagnostic=next((line for line in log.splitlines() if line.startswith("Engacer OS: ")),None)
if not (fault or status or diagnostic or "Unsupported import:" in log):
    raise AssertionError(log)
report=dict(build_id=manifest["build_id"],iso_sha256=receipt["iso_sha256"],source_commit=manifest["source_commit"],
            caller_sha256=hashlib.sha256((out/"caller.exe").read_bytes()).hexdigest(),
            module_shas={name:hashlib.sha256(data).hexdigest() for name,data in modules.items()},
            original_sha256=hashlib.sha256(original_bytes).hexdigest(),
            socket_received=observed, socket_expected=wire_out.hex(),
            passed_bulk=("USB_DISCOVERY_FOUND=00000000 00" in log and "WINUSB_LIFETIME=00000000 00" in log and log.count("Mapped PE image: winusb.sys")==1 and "WINUSB_DESCRIPTOR=00000000 12" in log and observed==wire_out.hex() and "WINUSB_BULK_OUT=00000000 07" in log
                         and re.search(r"(?m)^WINUSB_BULK_IN=00000000 07 [0-9a-f]{2} [0-9a-f]{2} 64 0f c2 98 0b$", log) is not None and not fault),
            before_registration=empty, remove=remove, reviewed=reviewed, registered=installed,
            msi_sha256=hashlib.sha256((out/"registered.msi").read_bytes()).hexdigest(),
            output=log, status=("0x"+status[1] if status else None),
            runtime_diagnostic=diagnostic,
            process_fault=(dict(zip(("vector","rip","address"),fault.groups())) if fault else None),
            scope="Original x64 WinUSB bulk I/O and descriptor diagnostic with an owned QEMU USB session")
(out/"winusb-trace.json").write_text(json.dumps(report,indent=2))
print(json.dumps(report,ensure_ascii=True))
