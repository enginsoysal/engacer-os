"""Detach a throttled USB storage device during a native xHCI transfer."""
import hashlib
import json
import os
from pathlib import Path
import runpy
import sys
import time
sys.argv[1:]=["--stage","13","--image-revision","stage13usb","--profile","compact"]
import native1 as n
from access_fixtures16 import clone
media=runpy.run_path("tools/build/media.py")
def main():
    baseline=json.loads(Path("build/m14-native/stage13usb/compact/results.json").read_bytes())
    assert baseline["passed"]
    source=(Path(os.environ["LOCALAPPDATA"])/"EngineOS/Tests/M6/m141-stage13usb-compact"
            /baseline["owned_fixture"]/"owned.img")
    work,disk,_=clone(n.ui,source,"m1413-usb-transfer-detach")
    backing=work/"usb.img"
    backing.write_bytes(media["gpt"](media["fat32"]([(2,b"HELLO   TXT",b"Independent USB payload\n")]),"USB detach test"))
    digest=hashlib.sha256(backing.read_bytes()).hexdigest()
    guest=n.ui.guest(work/"test",disk,media="installed",ready="M7_DESKTOP_READY",ram=128)
    n.ui.s.normal_boot(guest)
    def value(g,name):
        address,size=n.ui.symbol(name,installed=True)
        return int.from_bytes(n.ui.memory(g,address,size),'little')
    with guest as g:
        n.ui.Pointer(g).drain()
        initial=value(g,"dma_pages")
        g.qmp("blockdev-add",{"driver":"raw","node-name":"usbdata","file":{"driver":"file","filename":str(backing)}})
        g.qmp("object-add",{"qom-type":"throttle-group","id":"usbslow","limits":{"bps-read":1}})
        g.qmp("blockdev-add",{"driver":"throttle","node-name":"usbthrottled","throttle-group":"usbslow","file":"usbdata"})
        marker=len(g.log())
        g.qmp("device_add",{"driver":"usb-storage","id":"slowdisk","bus":"xhci.0","drive":"usbthrottled"})
        g.wait("M45_USB_CONNECTED",marker)
        deadline=time.monotonic()+1
        while not value(g,"bulk_waiting"):
            assert time.monotonic()<deadline,"no in-flight USB transfer"
            time.sleep(0.01)
        before=value(g,"dma_pages")
        g.qmp("device_del",{"id":"slowdisk"})
        g.wait("M1413_USB_TRANSFER_DISCONNECTED",marker)
        g.wait("M45_USB_DISCONNECTED",marker)
        assert value(g,"dma_pages")==initial and before==initial+7
        marker=len(g.log())
        g.qmp("device_add",{"driver":"usb-storage","id":"newdisk","bus":"xhci.0","drive":"usbdata"})
        g.wait("M45_USB_MASS_STORAGE_READY status=0x0000000000000000",marker)
        assert value(g,"dma_pages")==before
    assert hashlib.sha256(backing.read_bytes()).hexdigest()==digest
    report={"passed":True,"build_id":baseline["build_id"],"iso_sha256":baseline["iso_sha256"],
                      "in_flight_transfer_disconnected":True,"released_dma_pages":before-initial,
                      "replacement_probed":True,"backing_unchanged":True}
    print(json.dumps(report,indent=2))

if __name__ == "__main__":
    main()
