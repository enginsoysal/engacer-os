import hashlib, json, os, socket, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import replay7
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7","EngacerOS-M14STAGE13TPURGE"),("m14stage7","m14stage13tpurge")))
sys.meta_path.insert(0,replay7.ReplayLoader())
from window144_native import ROOT,StoppedDisk,c,clone,library,t,task,ui,output
out=Path(__file__).parent
manifest=json.loads(ui.manifest_path12().read_bytes())
receipt=json.loads((ROOT/"build/m14-native/stage13tpurge/compact/results.json").read_bytes())
iso=ROOT/"dist/EngacerOS-M14STAGE13TPURGE.iso"
if (not receipt["passed"] or receipt["build_id"]!=manifest["build_id"]
    or receipt["iso_sha256"]!=hashlib.sha256(iso.read_bytes()).hexdigest()):
    raise SystemExit("Media is outside audit provenance")
base=Path(os.environ["LOCALAPPDATA"])/"EngineOS/Tests/M6/m141-stage13tpurge-compact"/receipt["owned_fixture"]/"owned.img"
work,disk,_=clone(ui,base,"m1413-wdf-tpurge")
def boot(name,port=None):
    extra=["-cpu","max,x2apic=off,rdrand=on","-chardev",f"socket,id=owner-usb,host=127.0.0.1,port={port}","-device","usb-serial,bus=xhci.0,id=claimed,chardev=owner-usb,always-plugged=on"] if port else None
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
    volume.put("/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}/Kmdf.sys",(out/"Kmdf.sys").read_bytes())
finally:
    volume.close()
logs={}
observed={}
wire_out=bytes.fromhex("b2 55 18 a3 00 01 17")
wire_in=bytes.fromhex("64 0f c2 98 0b")
def usb_peer(listener):
    peer,_=listener.accept()
    with peer:
        peer.settimeout(100)
        received=bytearray()
        while len(received)<len(wire_out):
            data=peer.recv(256)
            if not data:
                raise RuntimeError("USB disconnected before the expected payload")
            received.extend(data)
        assert received==wire_out,received.hex()
        peer.sendall(wire_in)
        return received.hex()
for name,marker in (("seed","REGISTRY_SEEDED"),("reboot","REGISTRY_PERSISTED")):
    with socket.socket() as listener:
        listener.settimeout(45)
        listener.bind(("127.0.0.1",0));listener.listen()
        with ThreadPoolExecutor(max_workers=1) as executor:
            peer=executor.submit(usb_peer,listener)
            with boot("hardware-registry-"+name,port=listener.getsockname()[1]) as g:
                p=desktop(g)
                try:
                    log=task(g,p,12100)
                    if marker not in log.splitlines() or "M1413_WDF_TARGETPURGE_PASS" not in log.splitlines():
                        raise AssertionError(log)
                    logs[name]=log
                    observed[name]=peer.result()
                finally:
                    (out/(name+"-serial.log")).write_text(g.log(),encoding="utf-8")
report=dict(build_id=manifest["build_id"],iso_sha256=receipt["iso_sha256"],source_commit=manifest["source_commit"],
            caller_sha256=hashlib.sha256((out/"Kmdf.exe").read_bytes()).hexdigest(),
            driver_sha256=hashlib.sha256((out/"Kmdf.sys").read_bytes()).hexdigest(),
            output=logs,socket_received=observed,socket_sent=wire_in.hex(),scope="Native I/O target purge blocks USB transfer until restart; verified bidirectional socket bytes")
(out/"targetpurge-native.json").write_text(json.dumps(report,indent=2))
print(json.dumps(report,ensure_ascii=True))
