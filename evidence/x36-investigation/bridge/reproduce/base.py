from pathlib import Path
import sys,os
os.environ['LOCALAPPDATA']=str(Path(__file__).resolve().parent/'scratch')
sys.path.insert(0,str(Path('tests/m14').resolve()))
import h10_guest as h
from h08_base import ui,desktop,shot,wizard
w=Path(__file__).resolve().parent
import json
pin=json.loads((w/'pin.json').read_bytes())
iso,build=pin['iso'],pin['build']
h.PIN.update(build=build,iso=iso)
def clean(tree):
    assert not any(k.lower().startswith('/applications/windows/') or k.lower().endswith('.msi') for k in tree)
def main():
    if not __debug__: raise RuntimeError('No -O')
    h.media()
    out=w/'base'
    out.mkdir()
    desktop.c.OUT=out
    work=ui.q.new_work('x367base')
    disk=ui.q.sparse_disk(work/'owned.img',2*1024**3)
    (out/'disk').write_text(str(disk))
    report=dict(iso=iso,build=build,empty=h.digest(disk))
    with ui.guest(work/'install',disk,media='iso',ready='M6_WIZARD_READY',ram=512) as g:
        p=ui.Pointer(g)
        p.drain()
        for action in (2,50011,2,100,2,2,2):wizard(g,p,action)
        at=len(g.log())
        try:wizard(g,p,2)
        except TimeoutError:assert 'M6_PROGRESS' in g.log()[at:]
        g.wait('M6_INSTALL_PASS',at,900)
        p.drain()
        log=g.log()
        (out/'install.log').write_text(log,encoding='utf8')
        assert 'ENGINE_OS_KERNEL_ENTRY build='+build in log
        shot(g,out,'installed')
    with disk.open('rb') as f:
        gen,tree=h.catalog(f)
        clean(tree)
        report.update(generation=gen,files=sorted(tree),disk=h.digest(disk))
    h.save(out/'base.json',report)
if __name__=='__main__':main()




