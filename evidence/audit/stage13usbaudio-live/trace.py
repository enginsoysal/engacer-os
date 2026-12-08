import hashlib,json,os,re,shutil,socket,subprocess,sys,threading,time
from pathlib import Path
import replay7
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7","EngacerOS-M14STAGE13USBAUDIO"),("m14stage7","m14stage13usbaudio")))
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
             "/out:"+str(out/"Caller.exe"),out/"caller.obj",out/"kernel32.lib",out/"engacerdriver.lib"))
build_caller()
manifest=json.loads(ui.manifest_path12().read_bytes())
receipt=json.loads((ROOT/"build/m14-native/stage13usbaudio/compact/results.json").read_bytes())
iso=ROOT/"dist/EngacerOS-M14STAGE13USBAUDIO.iso"
if not receipt["passed"] or receipt["build_id"]!=manifest["build_id"] or receipt["iso_sha256"]!=hashlib.sha256(iso.read_bytes()).hexdigest():
    raise SystemExit("The installed guest does not match the recorded ISO")
base=Path(os.environ["LOCALAPPDATA"])/"EngineOS/Tests/M6/m141-stage13usbaudio-compact"/receipt["owned_fixture"]/"owned.img"
work,disk,_=clone(ui,base,"m1413-usbaudio-original-loader")
listener=socket.socket();listener.bind(("127.0.0.1",0));listener.listen(1);port=listener.getsockname()[1]
peer_box=[]
def hold_socket():
    peer,_=listener.accept();peer_box.append(peer);time.sleep(120)
server=threading.Thread(target=hold_socket,daemon=True);server.start()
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
names=("usbaudio2.sys","portcls.sys","wpprecorder.sys","wdfldr.sys","ks.sys","ksthunk.sys")
originals={name:(Path(os.environ["SystemRoot"])/"System32/drivers"/name).read_bytes() for name in names}
volume=StoppedDisk(disk,library())
try:
    volume.put(product+"7zFM.exe",(out/"Caller.exe").read_bytes())
    for name,payload in originals.items():volume.put(product+name,payload)
finally:volume.close()
with boot("usbaudio-original",usb=True) as g:
    p=desktop(g);start=len(g.log())
    try:output=task(g,p,12100)
    except AssertionError as error:output=str(error)
    serial=g.log()[start:]
listener.close()
for peer in peer_box:
    try:peer.close()
    except OSError:pass
fault=re.search(r"M8_PROCESS_FAULT vector=(0x[0-9a-f]+) rip=(0x[0-9a-f]+) address=(0x[0-9a-f]+)",serial,re.I)
entry=re.search(r"^WDM DriverEntry usbaudio2\.sys status=0x([0-9a-f]{8})$",output,re.I|re.M)
unresolved=re.findall(r"(?:Unsupported import|Unresolved driver routine): ([^\r\n]+)",output)
control=re.search(r"^USBAUDIO2_CONTROL_STATUS=([0-9a-f]{8}) USED=([0-9a-f]{8}) OUTPUT=([0-9a-f]{8})$",output,re.I|re.M)
report={"build_id":receipt["build_id"],"source_commit":manifest["source_commit"],"iso_sha256":receipt["iso_sha256"],
 "original_sha256":{name:hashlib.sha256(payload).hexdigest() for name,payload in originals.items()},
 "caller_sha256":hashlib.sha256((out/"Caller.exe").read_bytes()).hexdigest(),"device_model":"QEMU xHCI usb-serial; not a USB Audio Class device",
 "output":output,"serial":serial,"driver_entry_status":"0x"+entry[1] if entry else None,
 "control_status":"0x"+control[1] if control else None,"unresolved":unresolved,
 "process_fault":dict(zip(("vector","rip","address"),fault.groups())) if fault else None,
 "portcls_export_resolution":"Resolved app-private driver export: PORTCLS.SYS!PcInitializeAdapterDriver" in output,
 "audio_endpoint_or_stream_verified":False,
 "scope":"Unmodified x64 usbaudio2.sys dependency/import probe only; attached QEMU device is USB serial, not USB Audio Class"}
(out/"usbaudio-loader.json").write_text(json.dumps(report,indent=2),encoding="utf-8")
(out/"usbaudio-loader-serial.log").write_text(serial,encoding="utf-8")
print(json.dumps(report,ensure_ascii=True))
