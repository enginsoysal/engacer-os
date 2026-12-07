import hashlib, json, os, re, struct, sys
from pathlib import Path
import replay7
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7","EngacerOS-M14STAGE13HIDBUG"),("m14stage7","m14stage13hidbug")))
sys.meta_path.insert(0,replay7.ReplayLoader())
from window144_native import ROOT,StoppedDisk,c,clone,library,t,task,ui,output
out=Path(__file__).parent
manifest=json.loads(ui.manifest_path12().read_bytes())
receipt=json.loads((ROOT/"build/m14-native/stage13hidbug/compact/results.json").read_bytes())
iso=ROOT/"dist/EngacerOS-M14STAGE13HIDBUG.iso"
if (not receipt["passed"] or receipt["build_id"]!=manifest["build_id"]
    or receipt["iso_sha256"]!=hashlib.sha256(iso.read_bytes()).hexdigest()):
    raise SystemExit("Media is outside audit provenance")
base=Path(os.environ["LOCALAPPDATA"])/"EngineOS/Tests/M6/m141-stage13hidbug-compact"/receipt["owned_fixture"]/"owned.img"
work,disk,_=clone(ui,base,"m1413-hidbug-fixture")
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
with boot("driver-failure") as g:
    p=desktop(g)
    try:
        task(g,p,12100)
    except AssertionError:
        pass
    raw=ui.memory(g,ui.symbol('info8',installed=True)[0],496+16384)
    state,_,code=struct.unpack_from('<III',raw)
    diagnostic=raw[496:].split(b'\0',1)[0].decode(errors='replace')
    if code!=0xc0000409 or 'Private WDM driver bug check code=16780' not in diagnostic or 'UNEXPECTED_RETURN' in diagnostic:
        raise AssertionError((state,hex(code),diagnostic))
    resumed=task(g,p,12005)
    if '7-Zip' not in resumed:
        raise AssertionError(resumed)
report=dict(build_id=manifest['build_id'],iso_sha256=receipt['iso_sha256'],source_commit=manifest['source_commit'],
            fixture_sha256=hashlib.sha256(original_bytes).hexdigest(),caller_sha256=hashlib.sha256((out/'Kmdf.exe').read_bytes()).hexdigest(),
            exit_code=hex(code),diagnostic=diagnostic,recovered_app_output=resumed,passed=True)
(out/'wdm-bugcheck-trace.json').write_text(json.dumps(report,indent=2))
print(json.dumps(report,ensure_ascii=True))
