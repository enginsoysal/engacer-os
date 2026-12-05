"""Detach a throttled USB storage device during a native xHCI transfer."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import runpy
import secrets
import sys
import time
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("--uas", action="store_true")
parser.add_argument("--image-revision", default="stage13usb")
args=parser.parse_args()
revision=args.image_revision
sys.argv[1:]=["--stage","13","--image-revision",revision,"--profile","compact"]
import native1 as n
from access_fixtures16 import clone
import taskbar_observe as desktop
media=runpy.run_path("tools/build/media.py")
def main():
    baseline=json.loads(Path(f"build/m14-native/{revision}/compact/results.json").read_bytes())
    manifest=json.loads(n.ui.manifest_path12().read_bytes())
    iso=n.ui.ROOT/"dist"/(n.ui.IMAGE12+".iso")
    if (not baseline["passed"] or baseline["build_id"]!=manifest["build_id"]
            or baseline["iso_sha256"]!=manifest["artifacts"][iso.name]["sha256"]
            or baseline["iso_sha256"]!=n.ui.q.digest(iso)):
        raise RuntimeError("The installed USB baseline does not belong to this ISO")
    source=(Path(os.environ["LOCALAPPDATA"])/f"EngineOS/Tests/M6/m141-{revision}-compact"
            /baseline["owned_fixture"]/"owned.img")
    test_root=(Path(os.environ["LOCALAPPDATA"])/"EngineOS/Tests/M6").resolve()
    if not source.resolve().is_relative_to(test_root) or source.name!="owned.img":
        raise RuntimeError("The USB fixture is outside the disposable VM directory")
    work,disk,proof=clone(n.ui,source,"m1413-usb-transfer-detach")
    if proof["source_sha256"]!=proof["clone_sha256"] or disk.stat().st_size!=source.stat().st_size:
        raise RuntimeError("The owned test disk did not clone byte for byte")
    backing=work/"usb.img"
    replacement=work/"replacement.img"
    payload=secrets.token_bytes(3072)
    old_payload=secrets.token_bytes(len(payload))
    backing.write_bytes(media["gpt"](media["fat32"]([(2,b"HELLO   TXT",old_payload)]),
                                    "USB detach test"))
    replacement.write_bytes(media["gpt"](media["fat32"]([(2,b"HELLO   TXT",payload)]),"USB replacement"))
    digests={path:hashlib.sha256(path.read_bytes()).hexdigest() for path in (backing,replacement)}
    destination="/Users/Owner/Downloads/HELLO.TXT"
    try:
        n.ui.s.s.document(disk,destination)
    except AssertionError as error:
        if str(error)!="Expected persistent file not found: "+destination:
            raise
    else:
        raise AssertionError("The destination was already present before import")
    guest=n.ui.guest(work/"test",disk,media="installed",ready="M7_DESKTOP_READY",ram=128)
    n.ui.s.normal_boot(guest)
    def value(g,name):
        address,size=n.ui.symbol(name,installed=True)
        return int.from_bytes(n.ui.memory(g,address,size),'little')
    def attach(g, identifier, drive):
        if args.uas:
            g.qmp("device_add",{"driver":"usb-uas","id":identifier,"bus":"xhci.0","port":"3","attached":False})
            g.qmp("device_add",{"driver":"scsi-hd","id":identifier+"-lun","bus":identifier+".0","drive":drive})
            g.qmp("qom-set",{"path":"/machine/peripheral/"+identifier,"property":"attached","value":True})
        else:
            g.qmp("device_add",{"driver":"usb-storage","id":identifier,"bus":"xhci.0","drive":drive})
    with guest as g:
        pointer=n.ui.Pointer(g)
        pointer.drain()
        if "M7_DESKTOP_READY build="+baseline["build_id"] not in g.log():
            raise AssertionError("The guest did not boot the verified baseline build")
        initial=value(g,"dma_pages")
        g.qmp("blockdev-add",{"driver":"raw","node-name":"usbdata","file":{"driver":"file","filename":str(backing)}})
        g.qmp("object-add",{"qom-type":"throttle-group","id":"usbslow","limits":{"bps-read":1}})
        g.qmp("blockdev-add",{"driver":"throttle","node-name":"usbthrottled","throttle-group":"usbslow","file":"usbdata"})
        marker=len(g.log())
        attach(g,"slowdisk","usbthrottled")
        g.wait("M45_USB_CONNECTED",marker)
        deadline=time.monotonic()+1
        while not value(g,"uas_data_wait" if args.uas else "bulk_waiting"):
            if time.monotonic()>=deadline:
                raise TimeoutError("No in-flight USB transfer")
            time.sleep(0.01)
        before=value(g,"dma_pages")
        disconnect_start=time.monotonic()
        if args.uas:
            g.qmp("qom-set",{"path":"/machine/peripheral/slowdisk","property":"attached","value":False})
        else:
            g.qmp("device_del",{"id":"slowdisk"})
        g.wait("M1413_USB_UAS_DISCONNECTED" if args.uas else "M1413_USB_TRANSFER_DISCONNECTED",marker)
        g.wait("M45_USB_DISCONNECTED",marker)
        disconnect_ms=round((time.monotonic()-disconnect_start)*1000,1)
        if value(g,"dma_pages")!=initial or before!=initial+(8 if args.uas else 7):
            raise AssertionError("USB removal did not reclaim exactly the device DMA pages")
        if args.uas:
            g.qmp("device_del",{"id":"slowdisk-lun"})
            g.qmp("device_del",{"id":"slowdisk"})
        marker=len(g.log())
        g.qmp("blockdev-add",{"driver":"raw","node-name":"usbnew","file":{"driver":"file","filename":str(replacement)}})
        attach(g,"newdisk","usbnew")
        g.wait("M45_USB_MASS_STORAGE_READY status=0x0000000000000000",marker)
        if value(g,"dma_pages")!=before:
            raise AssertionError("The replacement device did not acquire the expected DMA pages")
        desktop.c.key(g,"esc")
        desktop.close_all(g,pointer)
        desktop.launch(g,pointer,"files",1)
        pointer.desktop(21000,True)
        drive=next(control[5] for control in desktop.f.current_controls(g) if 21100<=control[5]<21116)
        pointer.desktop(drive,True)
        desktop.c.key(g,"ret")
        pointer.desktop(21201,True)
        marker=len(g.log())
        pointer.desktop(21004,True)
        g.wait("M12_USB_COOPERATIVE_IMPORTED",marker)
    imported=n.ui.s.s.document(disk,destination)
    if imported!=payload:
        raise AssertionError("The imported bytes differ from the independently generated payload")
    for path,digest in digests.items():
        if hashlib.sha256(path.read_bytes()).hexdigest()!=digest:
            raise AssertionError(f"USB hot replacement changed the backing image {path.name}")
    reboot=n.ui.guest(work/"readback-boot",disk,media="installed",ready="M7_DESKTOP_READY",ram=128)
    n.ui.s.normal_boot(reboot)
    with reboot as g:
        g.wait("M7_DESKTOP_READY build="+baseline["build_id"])
    if n.ui.s.s.document(disk,destination)!=payload:
        raise AssertionError("The exact imported bytes did not survive the installed restart")
    report={"passed":True,"build_id":baseline["build_id"],"iso_sha256":baseline["iso_sha256"],
                      "transport":"UAS" if args.uas else "BOT","in_flight_transfer_disconnected":True,"released_dma_pages":before-initial,
                      "replacement_probed":True,"backing_unchanged":True,
                      "backing_sha256":digests[backing],"replacement_backing_sha256":digests[replacement],
                      "replacement_file_sha256":hashlib.sha256(imported).hexdigest(),
                      "destination_absent_before_import":True,"disk_only_reboots_after_import":1,
                      "previous_device_file_sha256":hashlib.sha256(old_payload).hexdigest(),
                      "random_payload_bytes":len(payload),"source_disk_sha256":proof["source_sha256"],
                      "host_observed_disconnect_ms":disconnect_ms}
    print(json.dumps(report,indent=2))

if __name__ == "__main__":
    main()
