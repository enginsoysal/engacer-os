"""Verify the stored artifacts after a cold boot of a clone. Never launch CMake here."""
from pathlib import Path
import sys
from h09b import load, disk, digest, snapshot, reference, CMAKE_SHA, copy_sparse, require, save
from h08_trial import ui, front, files, shot, desktop
from x10_disk import verify_install


def verify(folder,package):
    pin=load(folder.parent/'pin.json')
    ref=reference(package,CMAKE_SHA)
    obs=load(folder/'observation.json')
    require(obs['serial_terminal']['code']==0 and obs['verification']['matched']==9115,'install')
    out=folder/'cold'
    out.mkdir()
    desktop.c.OUT=out
    work,clone,proof=copy_sparse(disk(folder),'h09b-cold')
    require(clone.resolve()!=disk(folder).resolve() and
            proof['clone_sha256']==obs['disk_sha256'],'disk identity')
    (out/'disk').write_text(str(clone))
    vm=ui.guest(work/'app',clone,media='installed',ready='M7_DESKTOP_READY',ram=512,
                extra=['-cpu','max,x2apic=off,rdrand=on'])
    ui.s.normal_boot(vm)
    require(not any('.iso' in s.lower() or 'blkdebug' in s for s in vm.args),'boot media')
    save(out/'args.json',vm.args)
    try:
        with vm as g:
            g.sock.settimeout(45)
            p=ui.Pointer(g)
            front(g,p)
            require('M7_DESKTOP_READY build='+pin['build'] in g.log(),'boot')
            p.desktop(12208,True)
            p.drain()
            require(12200 in [r[5] for r in files.controls(g)],'missing registration')
            shot(g,out,'inventory')
            p.desktop(12200,True)
            p.drain()
            actions=[r[5] for r in files.controls(g) if 12000<=r[5]<12400]
            shot(g,out,'installed')
            require(12301 in actions or 12302 in actions,'no maintenance controls')
    finally:
        if vm.serial.exists():
            (out/'serial.log').write_bytes(vm.serial.read_bytes())
    require('M45_AHCI_CONTROLLER_QUARANTINED' not in (out/'serial.log').read_text(errors='replace'),'timeout')
    report=verify_install(clone,ref)
    s=snapshot(out,ref['root'])
    require(report['matched']==9115 and report['product']==obs['verification']['product'] and
            s['generation']==2 and s['saved']==load(folder/'final.json')['saved'],'persisted state')
    save(out/'verified.json',dict(clone=proof,actions=actions,registration=report,
                                  saved=s['saved'],disk_sha256=digest(clone)))
    print(folder.name,report['matched'],s['generation'],actions)


if __name__=='__main__':
    require(__debug__,'enable assertions')
    verify(Path(sys.argv[1]).resolve(),Path(sys.argv[2]))
