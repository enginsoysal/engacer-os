"""Cold boot only an owned copy of a stopped H09 failure and inspect offline."""
import hashlib
import json
from pathlib import Path
import sys
from h08_trial import BUILD, MSI, CMAKE_SHA, require, save, copy_sparse, catalog, read, sha, ui, front


def state(disk):
    with disk.open('rb') as f:
        generation,entries=catalog(f)
        require(sha(read(f,entries[MSI]))==CMAKE_SHA,'changed MSI')
        items={k:sha(read(f,v)) if v[3]==1 else None for k,v in entries.items()
               if k.startswith('/Applications/Windows/')}
        f.seek(0)
        return dict(generation=generation,items=items,disk=hashlib.file_digest(f,'sha256').hexdigest())


def reboot(folder):
    obs=json.loads((folder/'observation.json').read_bytes())
    require(obs['serial_terminal']['code']==1117 and obs['quarantine']==[4],'wrong run')
    disk=Path((folder/'disk').read_text())
    out=folder/'cold'
    out.mkdir()
    work,clone,proof=copy_sparse(disk,'h09-reboot')
    require(clone.resolve()!=disk.resolve() and proof['clone_sha256']==obs['disk_sha256'],'copy')
    (out/'disk').write_text(str(clone))
    pre=state(clone)
    save(out/'pre.json',pre)
    vm=ui.guest(work/'app',clone,media='installed',ready='M7_DESKTOP_READY',ram=512,
                extra=['-cpu','max,x2apic=off,rdrand=on'])
    ui.s.normal_boot(vm)
    require(not any('.iso' in s.lower() or 'blkdebug' in s for s in vm.args),'boot media')
    save(out/'args.json',vm.args)
    try:
        with vm as g:
            front(g,ui.Pointer(g))
            require('M7_DESKTOP_READY build='+BUILD in g.log(),'boot')
    finally:
        if vm.serial.exists():
            (out/'serial.log').write_bytes(vm.serial.read_bytes())
    post=state(clone)
    save(out/'post.json',post)
    for row in (pre,post):
        print(folder.name,row['generation'],len(row['items']),list(row['items'])[:4])
        require(not any(k.endswith('/product.bin') for k in row['items']),'registration')
    require('M45_AHCI_CONTROLLER_QUARANTINED' not in (out/'serial.log').read_text(errors='replace'),'timeout')


if __name__=='__main__':
    require(__debug__,'enable assertions')
    reboot(Path(sys.argv[1]).resolve())
