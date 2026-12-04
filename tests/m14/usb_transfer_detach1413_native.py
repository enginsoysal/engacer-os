"""Detach a throttled USB storage device during a native xHCI transfer."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import runpy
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
    assert baseline["passed"]
    source=(Path(os.environ["LOCALAPPDATA"])/f"EngineOS/Tests/M6/m141-{revision}-compact"
            /baseline["owned_fixture"]/"owned.img")
    work,disk,_=clone(n.ui,source,"m1413-usb-transfer-detach")
    backing=work/"usb.img"
    payload=b"Independent USB payload\n"
    backing.write_bytes(media["gpt"](media["fat32"]([(2,b"HELLO   TXT",payload)]),"USB detach test"))
    digest=hashlib.sha256(backing.read_bytes()).hexdigest()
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
        initial=value(g,"dma_pages")
        g.qmp("blockdev-add",{"driver":"raw","node-name":"usbdata","file":{"driver":"file","filename":str(backing)}})
        g.qmp("object-add",{"qom-type":"throttle-group","id":"usbslow","limits":{"bps-read":1}})
        g.qmp("blockdev-add",{"driver":"throttle","node-name":"usbthrottled","throttle-group":"usbslow","file":"usbdata"})
        marker=len(g.log())
        attach(g,"slowdisk","usbthrottled")
        g.wait("M45_USB_CONNECTED",marker)
        deadline=time.monotonic()+1
        while not value(g,"uas_data_wait" if args.uas else "bulk_waiting"):
            assert time.monotonic()<deadline,"no in-flight USB transfer"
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
        assert value(g,"dma_pages")==initial and before==initial+(8 if args.uas else 7)
        if args.uas:
            g.qmp("device_del",{"id":"slowdisk-lun"})
            g.qmp("device_del",{"id":"slowdisk"})
        marker=len(g.log())
        attach(g,"newdisk","usbdata")
        g.wait("M45_USB_MASS_STORAGE_READY status=0x0000000000000000",marker)
        assert value(g,"dma_pages")==before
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
    imported=n.ui.s.s.document(disk,"/Users/Owner/Downloads/HELLO.TXT")
    assert imported==payload,imported
    assert hashlib.sha256(backing.read_bytes()).hexdigest()==digest
    report={"passed":True,"build_id":baseline["build_id"],"iso_sha256":baseline["iso_sha256"],
                      "transport":"UAS" if args.uas else "BOT","in_flight_transfer_disconnected":True,"released_dma_pages":before-initial,
                      "replacement_probed":True,"backing_unchanged":True,
                      "replacement_file_sha256":hashlib.sha256(imported).hexdigest(),
                      "host_observed_disconnect_ms":disconnect_ms}
    print(json.dumps(report,indent=2))

if __name__ == "__main__":
    main()
