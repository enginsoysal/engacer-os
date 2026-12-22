"""Observe the installed-app list and MSI recovery path after an actual H09 failure."""
import json
from pathlib import Path
import sys
import time
from h08_trial import BUILD, MSI, require, save, copy_sparse, ui, front, desktop, files, shot
from h09_reboot import state


def recover(source,out,retry=False,build=BUILD,expected_disk=None):
    out.mkdir()
    desktop.c.OUT=out
    if expected_disk:
        expected=expected_disk
    elif retry:
        expected=json.loads((source/'post.json').read_bytes())['disk']
    else:
        obs=json.loads((source/'observation.json').read_bytes())
        require(obs['serial_terminal']['code']==1117 and obs['quarantine']==[4],'wrong source')
        expected=obs['disk_sha256']
    original=Path((source/'disk').read_text())
    work,disk,proof=copy_sparse(original,'h09a-recover')
    require(disk.resolve()!=original.resolve() and proof['clone_sha256']==expected,'copy')
    (out/'disk').write_text(str(disk))
    save(out/'pre.json',state(disk))
    vm=ui.guest(work/'app',disk,media='installed',ready='M7_DESKTOP_READY',ram=512,
                extra=['-cpu','max,x2apic=off,rdrand=on'])
    ui.s.normal_boot(vm)
    require(not any('.iso' in s.lower() or 'blkdebug' in s for s in vm.args),'boot media')
    save(out/'args.json',vm.args)
    report={'clone':proof}
    try:
        with vm as g:
            g.sock.settimeout(45)
            p=ui.Pointer(g)
            front(g,p)
            require('M7_DESKTOP_READY build='+build in g.log(),'boot')
            def inspect(name):
                p.drain()
                actions=sorted(r[5] for r in files.controls(g) if 12000<=r[5]<12400)
                report[name]=actions
                save(out/'actions.json',report)
                print(name,actions,flush=True)
                shot(g,out,name)
                return actions
            require(12208 in inspect('start'),'apps button')
            p.desktop(12208,True)
            inventory=inspect('inventory')
            if 12200 in inventory:
                p.desktop(12200,True)
            else:
                desktop.close_all(g,p)
                desktop.launch(g,p,'files',1)
                files.visit(g,p,MSI.rsplit('/',1)[0])
                at=len(g.log())
                files.double(g,p,files.item(g,p,Path(MSI).name))
                g.wait('M8_JOB_DONE',at,600)
            actions=inspect('selected')
            if retry:
                require(12002 in actions and 12001 not in actions and 12003 not in actions,
                        'recheck installation path')
                return
            if 12003 in actions and 12004 in actions:
                p.desktop(12004,True)
                actions=inspect('back')
            require(12002 in actions,'no recovery action')
            p.desktop(12002,True)
            require(12003 in inspect('confirm'),'no confirmation')
            at=len(g.log())
            p.desktop(12003,True,settle=False)
            deadline=time.monotonic()+120
            while time.monotonic()<deadline and 'M8_JOB_' not in g.log()[at:]:
                time.sleep(.5)
            report['job']=g.log()[at:]
            inspect('end')
            require('M8_JOB_' in report['job'],'no job')
    finally:
        if vm.serial.exists():
            (out/'serial.log').write_bytes(vm.serial.read_bytes())
        save(out/'post.json',state(disk))


if __name__=='__main__':
    require(__debug__,'enable assertions')
    recover(Path(sys.argv[1]),Path(sys.argv[2]),sys.argv[3:]==['--retry'])
