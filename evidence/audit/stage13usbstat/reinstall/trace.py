import hashlib, json, os, re, subprocess, sys
from pathlib import Path
import replay7
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7","EngacerOS-M14STAGE13USBSTAT"),("m14stage7","m14stage13usbstat")))
sys.meta_path.insert(0,replay7.ReplayLoader())
from window144_native import ROOT,StoppedDisk,c,clone,library,t,task,ui,output
out=Path(__file__).parent
manifest=json.loads(ui.manifest_path12().read_bytes())
receipt=json.loads((ROOT/"build/m14-native/stage13usbstat/compact/results.json").read_bytes())
iso=ROOT/"dist/EngacerOS-M14STAGE13USBSTAT.iso"
if (not receipt["passed"] or receipt["build_id"]!=manifest["build_id"]
    or receipt["iso_sha256"]!=hashlib.sha256(iso.read_bytes()).hexdigest()):
    raise SystemExit("Media is outside audit provenance")
base=Path(os.environ["LOCALAPPDATA"])/"EngineOS/Tests/M6/m141-stage13usbstat-compact"/receipt["owned_fixture"]/"owned.img"
work,disk,_=clone(ui,base,"m1413-winusb-file-reinstall")
def boot(name,usb=False):
    extra=["-cpu","max,x2apic=off,rdrand=on","-chardev","null,id=owner-usb","-device","usb-serial,bus=xhci.0,id=claimed,chardev=owner-usb,always-plugged=on"] if usb else None
    vm=ui.guest(work/name,disk,media="installed",ready="M7_DESKTOP_READY",ram=128,extra=extra)
    ui.s.normal_boot(vm)
    return vm
def desktop(g):
    g.wait("M7_DESKTOP_READY build="+receipt["build_id"])
    pointer=ui.Pointer(g);pointer.drain();c.key(g,"esc");t.close_all(g,pointer)
    t.launch(g,pointer,"windows apps",19)
    return pointer

product="/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"
original=(Path(os.environ["SystemRoot"])/"System32/drivers/winusb.sys").read_bytes()
def stage_probe(stale=0):
    subprocess.run(["clang","--target=x86_64-pc-windows-msvc","-std=c17","-fshort-wchar","-O2","-ffreestanding",
                    "-fno-builtin","-fno-stack-protector","-Wall","-Wextra","-Werror",
                    "-I",str(ROOT/"include"),f"-DOLD_SESSION={stale}ULL","-c","caller.c","-o","caller.obj"],cwd=out,check=True)
    subprocess.run(["lld-link","/nodefaultlib","/timestamp:0","/out:Kmdf.exe","caller.obj","/subsystem:console",
                    "/entry:entry","kernel32.lib","engacerdriver.lib"],cwd=out,check=True)
    caller=(out/"Kmdf.exe").read_bytes()
    volume=StoppedDisk(disk,library())
    try:
        volume.put(product+"/7zFM.exe",caller)
        volume.put(product+"/winusb.sys",original)
        for name in ("winusb.dll","ucrtbase.dll"):
            volume.put(product+"/"+name,(Path(os.environ["SystemRoot"])/"System32"/name).read_bytes())
    finally:
        volume.close()
    return hashlib.sha256(caller).hexdigest()
def token(log):
    halves=[re.search(r"(?m)^WINUSB_SESSION_"+half+r"=([0-9a-f]{8}) 00$",log) for half in ("HIGH","LOW")]
    if not all(halves): raise AssertionError(log)
    return int(''.join(match[1] for match in halves),16)
with boot("install-product") as g:
    p=desktop(g);p.desktop(12001,True);task(g,p,12003)
first_hash=stage_probe()
with boot("first-installation",usb=True) as g:
    p=desktop(g); first=task(g,p,12100)
    old=token(first)
    p.desktop(12002,True); remove=task(g,p,12003)
    p.desktop(12001,True); install=task(g,p,12003)
second_hash=stage_probe(old)
with boot("second-installation",usb=True) as g:
    p=desktop(g); second=task(g,p,12100)
    current=token(second)
report=dict(build_id=manifest["build_id"],iso_sha256=receipt["iso_sha256"],source_commit=manifest["source_commit"],
            original_sha256=hashlib.sha256(original).hexdigest(),caller_hashes=[first_hash,second_hash],
            old_session=hex(old),current_session=hex(current),first=first,remove=remove,install=install,second=second,
            passed=(old!=current and all("WINUSB_NEW_DESCRIPTOR=00000000 12" in log for log in (first,second))
                    and all(marker in second for marker in (
                        "WINUSB_STALE_CONTROL=00000006 00","WINUSB_STALE_CLOSE=00000006 00",
                        "WINUSB_STALE_LINK=00000002 00"))),
            scope="Original WinUSB DLL on a newly installed application after stale Win32 USB handle and interface link rejection")
(out/"generation.json").write_text(json.dumps(report,indent=2))
print(json.dumps(report,ensure_ascii=True))
