"""Install the second app into a verified disposable generation-2 disk clone."""
import json
import os
from pathlib import Path
from helper261204_baseline_qemu import (
    ROOT, StoppedDisk, clone, desktop, files, front, library, task, ui, choose_file,
)

B = "/Applications/Windows/{A23B657D-838B-4C9B-8F9D-386E50C1A76B}"


def main():
    home = Path(os.environ["LOCALAPPDATA"])
    release = "R261204" in ui.IMAGE12
    receipt = "evidence/2612/04/release-ordinary-reinstall/results.json" if release else "evidence/2612/03/release-reinstall/results.json"
    prior = json.loads((ROOT / receipt).read_text())
    assert prior["passed"] and prior["build_id"] == json.loads(ui.manifest_path12().read_text())["build_id"]
    fixture = prior["owned_fixture"]
    assert len(fixture) == 32 and all(ch in "0123456789abcdef" for ch in fixture)
    source = home / "EngineOS/Tests/M6/m14-2612-03-live-generation" / fixture / "owned.img"
    work, disk, clone_receipt = clone(ui, source, "m2612-04-app-pair")
    package = home / "EngacerOS/Research/M14/0/npp.8.9.9.1.Installer.x64.msi"
    download = "/Users/Owner/Downloads/" + package.name
    volume = StoppedDisk(disk, library())
    try:
        volume.put(download, package.read_bytes())
    finally:
        volume.close()
    out = ROOT / "evidence/2612/04" / ("release-app-pair" if release else "app-pair")
    out.mkdir(parents=True, exist_ok=True)
    guest = ui.guest(work / "install-b", disk, media="installed", ready="M7_DESKTOP_READY", ram=128)
    ui.s.normal_boot(guest)
    result = dict(passed=False, build_id=prior["build_id"], fixture=work.name, clone=clone_receipt)
    try:
        with guest as g:
            assert "M7_DESKTOP_READY build=" + prior["build_id"] in g.log()
            p = ui.Pointer(g)
            front(g, p)
            p.desktop(12013, True)
            assert desktop.c.flag(g, "picker12") == 9
            p.desktop(54019, True)
            desktop.c.key(g, "ctrl", "a")
            desktop.c.type_text(g, "/Users/Owner/Downloads")
            desktop.c.key(g, "ret")
            p.drain()
            choose_file(g, p, download)
            p.desktop(54011, True)
            assert "M147_NATIVE_MSI_READ_ONLY_PLAN_PASS" in task(g, p, 12000)
            p.desktop(12001, True)
            task(g, p, 12003, timeout=600)
            assert B + "/product.bin" in files.entries(g)
            result["passed"] = True
    finally:
        (out / "serial.log").write_text(guest.log(), encoding="utf-8")
        (out / "results.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
