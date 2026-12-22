"""Install the pinned MSI on a new X10 VM. Stage only the original installer offline."""
import json
import os
from pathlib import Path
import hashlib
import sys

os.environ['ENGACER12_IMAGE'] = 'EngacerOS-M14LOCAL'
from helper261204_baseline_qemu import ui, desktop, files, front, task, A
from lumen_qemu import wizard, shot
from x10_disk import catalog, read, require
from fixture1 import StoppedDisk, library
from x10_msi_reference import CMAKE_SHA, sha


MSI='/Users/Owner/Downloads/cmake-4.5.1-windows-x86_64.msi'
BUILD='bce91154683776a47000a65e6231605c'

def main(out,package,build=BUILD,expected_iso='6cb0daf72802204b7c4645ac38a4b5ea45ab0536749f051b6011ca60fa9713ff'):
    require(__debug__, 'VM assertions required')
    iso = Path('dist/EngacerOS-M14LOCAL.iso')
    digest = hashlib.sha256(iso.read_bytes()).hexdigest()
    require(digest == expected_iso, 'unexpected ISO')
    out.mkdir(parents=True, exist_ok=False)
    desktop.c.OUT = out
    work = ui.q.new_work('x10-qa02')
    disk = ui.q.sparse_disk(work/'owned.img', 2*1024**3)
    (out/'disk').write_text(str(disk))
    report = dict(iso=digest)
    with ui.guest(work/'install', disk, media='iso', ready='M6_WIZARD_READY', ram=512) as g:
        p = ui.Pointer(g)
        p.drain()
        for action in (2,50011,2,100,2,2,2):
            wizard(g,p,action)
        at = len(g.log())
        try:
            wizard(g,p,2)
        except TimeoutError:
            # A synchronous install can outlast the pointer's 120 second wait.
            require('M6_PROGRESS' in g.log()[at:], 'installation did not start')
            report['pointer_timeout'] = True
        g.wait('M6_INSTALL_PASS',at,900)
        p.drain()
        (out/'install.log').write_text(g.log(),encoding='utf-8')
        shot(g,out,'installed-os')
    application(out, work, disk, report, package,build)


def application(out, work, disk, report, package,build=BUILD):
    desktop.c.OUT = out
    with disk.open('rb') as f:
        generation, entries = catalog(f)
        require(not any(k.startswith('/Applications/Windows/') for k in entries), 'preinstalled')
        require(MSI not in entries, 'installer already present')
    raw = package.read_bytes()
    require(sha(raw) == CMAKE_SHA, 'original MSI')
    vol = StoppedDisk(disk, library())
    try:
        vol.put(MSI, raw)
    finally:
        vol.close()
    with disk.open('rb') as f:
        _, entries = catalog(f)
        data = read(f, entries[MSI])
        require(data == raw, 'different MSI')
        report.update(before=generation, msi=hashlib.sha256(data).hexdigest())
        f.seek(0)
        report['disk']=hashlib.file_digest(f,'sha256').hexdigest()
    require('ENGINE_OS_KERNEL_ENTRY build='+build in (out/'install.log').read_text(encoding='utf-8'),'build')
    (out/'base.json').write_text(json.dumps(report,indent=2))


if __name__=='__main__':
    main(Path(sys.argv[1]).resolve(),Path(sys.argv[2]))
