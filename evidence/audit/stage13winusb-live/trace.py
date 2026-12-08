import hashlib,json,os,re,shutil,socket,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import replay7
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7","EngacerOS-M14STAGE13HIDUSB"),("m14stage7","m14stage13hidusb")))
sys.meta_path.insert(0,replay7.ReplayLoader())
from window144_native import ROOT,StoppedDisk,clone,library,t,task,ui

out=Path(__file__).parent
def command(args):
    result=subprocess.run([str(value) for value in args],capture_output=True,text=True)
    if result.returncode:raise RuntimeError(result.stdout+result.stderr)

def build_caller():
    clang,lld=shutil.which("clang"),shutil.which("lld-link")
    if not clang or not lld:raise RuntimeError("clang and lld-link are required")
    for dll,symbols in (("kernel32",("ExitProcess","GetStdHandle","WriteFile")),
                        ("engacerdriver",("EngacerDriverControlExW",))):
        definition=out/(dll+".def")
        definition.write_text("LIBRARY "+dll+".dll\nEXPORTS\n"+"\n".join(symbols)+"\n",encoding="ascii")
        command((lld,"/lib","/machine:x64","/def:"+str(definition),"/out:"+str(out/(dll+".lib"))))
    command((clang,"--target=x86_64-pc-windows-msvc","-O2","-Wall","-Wextra","-Werror",
             "-ffreestanding","-fno-builtin","-fno-stack-protector","-I",ROOT/"include","-c",
             out/"caller.c","-o",out/"caller.obj"))
    command((lld,"/nodefaultlib","/timestamp:0","/subsystem:console","/entry:entry","/dynamicbase","/fixed:no",
             "/out:"+str(out/"Kmdf.exe"),out/"caller.obj",out/"kernel32.lib",out/"engacerdriver.lib"))

build_caller()
manifest=json.loads(ui.manifest_path12().read_bytes())
receipt=json.loads((ROOT/"build/m14-native/stage13hidusb/compact/results.json").read_bytes())
iso=ROOT/"dist/EngacerOS-M14STAGE13HIDUSB.iso"
if not receipt["passed"] or receipt["build_id"]!=manifest["build_id"] or receipt["iso_sha256"]!=hashlib.sha256(iso.read_bytes()).hexdigest():
    raise SystemExit("The installed guest does not match the recorded ISO")
base=Path(os.environ["LOCALAPPDATA"])/"EngineOS/Tests/M6/m141-stage13hidusb-compact"/receipt["owned_fixture"]/"owned.img"
work,disk,_=clone(ui,base,"m1413-winusb-current-build")
port=0
def boot(name,usb=False):
    extra=["-cpu","max,x2apic=off,rdrand=on"]
    if usb:extra += ["-chardev",f"socket,id=owner-usb,host=127.0.0.1,port={port}","-device","usb-serial,bus=xhci.0,id=claimed,chardev=owner-usb,always-plugged=on"]
    vm=ui.guest(work/name,disk,media="installed",ready="M7_DESKTOP_READY",ram=128,extra=extra)
    ui.s.normal_boot(vm);return vm
def desktop(g):
    g.wait("M7_DESKTOP_READY build="+receipt["build_id"])
    pointer=ui.Pointer(g);pointer.drain();t.close_all(g,pointer);t.launch(g,pointer,"windows apps",19)
    return pointer
with boot("install-product") as g:
    p=desktop(g);p.desktop(12001,True);task(g,p,12003)
product="/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}/"
volume=StoppedDisk(disk,library())
try:
    volume.put(product+"7zFM.exe",(out/"Kmdf.exe").read_bytes())
    volume.put(product+"winusb.sys",(Path(os.environ["SystemRoot"])/"System32/drivers/winusb.sys").read_bytes())
finally:volume.close()
wire_out=bytes.fromhex("b50be19fc4f8c8d2e641217e7e")
wire_in=bytes.fromhex("0889581360c38517b9")
def exchange(listener):
    listener.settimeout(60);peer,_=listener.accept();observed=bytearray()
    response_sent=False
    with peer:
        peer.settimeout(30)
        while len(observed)<len(wire_out):
            chunk=peer.recv(256)
            if not chunk:break
            observed.extend(chunk)
        if observed==wire_out:
            peer.sendall(wire_in);response_sent=True
    return observed.hex(),response_sent
with socket.socket() as listener,ThreadPoolExecutor(max_workers=1) as executor:
    listener.bind(("127.0.0.1",0));listener.listen(1);port=listener.getsockname()[1]
    peer=executor.submit(exchange,listener)
    with boot("winusb-original",usb=True) as g:
        p=desktop(g);start=len(g.log())
        try:output=task(g,p,12100)
        except AssertionError as error:output=str(error)
        serial=g.log()[start:]
    received,response_sent=peer.result(timeout=40)
fault=re.search(r"M8_PROCESS_FAULT vector=(0x[0-9a-f]+) rip=(0x[0-9a-f]+) address=(0x[0-9a-f]+)",serial,re.I)
expected_in="WINUSB_BULK_IN=00000000 0b b1 00 08 89 58 13 60 c3 85 17 b9"
expected_out="WINUSB_BULK_OUT=00000000 0d b5 0b e1 9f c4 f8 c8 d2 e6 41 21 7e 7e"
report={"build_id":receipt["build_id"],"source_commit":manifest["source_commit"],"iso_sha256":receipt["iso_sha256"],
 "original_winusb_sha256":hashlib.sha256((Path(os.environ["SystemRoot"])/"System32/drivers/winusb.sys").read_bytes()).hexdigest(),
 "caller_sha256":hashlib.sha256((out/"Kmdf.exe").read_bytes()).hexdigest(),"device_model":"QEMU xHCI usb-serial via host socket",
 "host_received":received,"host_expected":wire_out.hex(),"host_reply":wire_in.hex(),"host_reply_sent":response_sent,"output":output,
 "process_fault":dict(zip(("vector","rip","address"),fault.groups())) if fault else None,
 "passed_wire_exchange":received==wire_out.hex() and response_sent and expected_out in output and expected_in in output and not fault,
 "passed_descriptor":bool(re.search(r"WINUSB_DESCRIPTOR=00000000 12 12 01 00 02 00 00 00 08 03 04 01 60 00 04 01 02 04 01",output)),
 "scope":"Unmodified x64 Microsoft WinUSB over one QEMU virtual FTDI-like serial device; not cancellation, physical USB, app-pair ownership or release qualification"}
(out/"winusb-live.json").write_text(json.dumps(report,indent=2),encoding="utf-8")
(out/"winusb-live-serial.log").write_text(serial,encoding="utf-8")
print(json.dumps(report,ensure_ascii=True))
if not report["passed_wire_exchange"] or not report["passed_descriptor"]:raise SystemExit("Original WinUSB device operation failed")
