import hashlib,json,os,re,shutil,subprocess,sys
from pathlib import Path
import replay7
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7","EngacerOS-M14STAGE13"),("m14stage7","m14stage13")))
sys.meta_path.insert(0,replay7.ReplayLoader())
os.environ["ENGACER12_IMAGE"]="EngacerOS-M14STAGE13"
from window144_native import ROOT,StoppedDisk,clone,library,t,task,ui

out=Path(__file__).parent
def command(args):
    result=subprocess.run([str(value) for value in args],capture_output=True,text=True)
    if result.returncode:raise RuntimeError(result.stdout+result.stderr)

clang,lld=shutil.which("clang"),shutil.which("lld-link")
if not clang or not lld:raise RuntimeError("clang and lld-link are required")
for dll,symbols in (("ntoskrnl",("KeInitializeDpc","KeInsertQueueDpc","KeIsExecutingDpc","KeGetCurrentIrql",
                                  "KeInitializeEvent","KeSetEvent","KeWaitForSingleObject","KeInitializeMutex",
                                  "KeReleaseMutex","IofCompleteRequest")),
                    ("kernel32",("ExitProcess","GetStdHandle","WriteFile")),
                    ("engacerdriver",("EngacerDriverControlExW",))):
    definition=out/(dll+".def")
    library_name=dll+(".exe" if dll=="ntoskrnl" else ".dll")
    definition.write_text("LIBRARY "+library_name+"\nEXPORTS\n"+"\n".join(symbols)+"\n",encoding="ascii")
    command((lld,"/lib","/machine:x64","/def:"+str(definition),"/out:"+str(out/(dll+".lib"))))
command((clang,"--target=x86_64-pc-windows-msvc","-O2","-Wall","-Wextra","-Werror",
         "-ffreestanding","-fno-builtin","-fno-stack-protector","-I",ROOT/"include","-c",
         out/"driver.c","-o",out/"driver.obj"))
command((lld,"/driver","/nodefaultlib","/timestamp:0","/subsystem:native","/entry:DriverEntry",
         "/dynamicbase","/fixed:no","/out:"+str(out/"fixture.sys"),out/"driver.obj",out/"ntoskrnl.lib"))
command((clang,"--target=x86_64-pc-windows-msvc","-O2","-Wall","-Wextra","-Werror",
         "-ffreestanding","-fno-builtin","-fno-stack-protector","-I",ROOT/"include","-c",
         out/"caller.c","-o",out/"caller.obj"))
command((lld,"/nodefaultlib","/timestamp:0","/subsystem:console","/entry:entry","/dynamicbase","/fixed:no",
         "/out:"+str(out/"Caller.exe"),out/"caller.obj",out/"kernel32.lib",out/"engacerdriver.lib"))

manifest=json.loads(ui.manifest_path12().read_bytes())
receipt=json.loads((ROOT/"build/m14-native/stage13/compact/results.json").read_bytes())
iso=ROOT/"dist/EngacerOS-M14STAGE13.iso"
if not receipt["passed"] or receipt["build_id"]!=manifest["build_id"] or receipt["iso_sha256"]!=hashlib.sha256(iso.read_bytes()).hexdigest():
    raise SystemExit("The installed guest does not match the recorded ISO")
base=Path(os.environ["LOCALAPPDATA"])/"EngineOS/Tests/M6/m141-stage13-compact"/receipt["owned_fixture"]/"owned.img"
work,disk,_=clone(ui,base,"m1413-direct-dpc-queue-repaired")
def boot(name):
    vm=ui.guest(work/name,disk,media="installed",ready="M7_DESKTOP_READY",ram=128)
    ui.s.normal_boot(vm)
    return vm
def desktop(g):
    g.wait("M7_DESKTOP_READY build="+receipt["build_id"])
    pointer=ui.Pointer(g);pointer.drain();t.close_all(g,pointer)
    t.launch(g,pointer,"windows apps",19)
    return pointer
with boot("install-product") as g:
    p=desktop(g);p.desktop(12001,True);task(g,p,12003)
product="/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}/"
volume=StoppedDisk(disk,library())
try:
    volume.put(product+"7zFM.exe",(out/"Caller.exe").read_bytes())
    volume.put(product+"fixture.sys",(out/"fixture.sys").read_bytes())
finally:volume.close()
with boot("native-dpc-queue") as g:
    p=desktop(g);marker=len(g.log())
    try:output=task(g,p,12100)
    except AssertionError as error:output=str(error)
    serial=g.log()[marker:]
fault=re.search(r"M8_PROCESS_FAULT vector=(0x[0-9a-f]+) rip=(0x[0-9a-f]+) address=(0x[0-9a-f]+)",serial,re.I)
status=re.search(r"^WDM_DPC_QUEUE_STATUS=([0-9a-f]{8})$",output,re.I|re.M)
entry=re.search(r"^WDM DriverEntry fixture\.sys status=0x([0-9a-f]{8})$",output,re.I|re.M)
report={"build_id":receipt["build_id"],"source_commit":manifest["source_commit"],"iso_sha256":receipt["iso_sha256"],
 "caller_sha256":hashlib.sha256((out/"Caller.exe").read_bytes()).hexdigest(),
 "fixture_sha256":hashlib.sha256((out/"fixture.sys").read_bytes()).hexdigest(),
 "driver_entry_status":"0x"+entry[1] if entry else None,"control_status":"0x"+status[1] if status else None,
 "duplicate_queued_dpc_rejected":bool(status and status[1]=="00000000"),
 "preserved_first_queue_arguments":bool(status and status[1]=="00000000"),
 "dpc_callback_irql_and_execution_state_verified":bool(status and status[1]=="00000000"),
 "dpc_event_signal_previous_states_verified":bool(status and status[1]=="00000000"),
 "recursive_dispatch_mutex_release_counts_verified":bool(status and status[1]=="00000000"),
 "output":output,"serial":serial,
 "process_fault":dict(zip(("vector","rip","address"),fault.groups())) if fault else None,
 "scope":"Native app-private WDM fixture tests direct DPC queue coalescing, arguments, execution level and recursive dispatcher mutexes"}
if not (status and status[1]=="00000000" and entry and entry[1]=="00000000" and not fault):
    (out/"wdm-dpc-queue-trace.json").write_text(json.dumps(report,indent=2),encoding="utf-8")
    (out/"wdm-dpc-queue-serial.log").write_text(serial,encoding="utf-8")
    raise AssertionError(output)
(out/"wdm-dpc-queue-trace.json").write_text(json.dumps(report,indent=2),encoding="utf-8")
(out/"wdm-dpc-queue-serial.log").write_text(serial,encoding="utf-8")
print(json.dumps(report,ensure_ascii=True))
