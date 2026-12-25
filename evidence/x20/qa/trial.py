from base import *
from helper261204_baseline_qemu import files,worker_output
import re,time,subprocess,tempfile,os
if not __debug__:raise RuntimeError('No -O')
name=sys.argv[1]
h.media()
src=w/'base'
out=w/name
out.mkdir()
desktop.c.OUT=out
orig=h.load(src/'base.json')
work,disk,proof=h.copy_sparse(h.disk(src),'x20probe')
assert disk.resolve()!=h.disk(src).resolve()
assert proof['source_sha256']==proof['clone_sha256']==orig['disk']
(out/'disk').write_text(str(disk))
down='/Users/Owner/Downloads/'
target=down+'candidate.exe'
cases=h.load(w/'fixtures.json')
instrument=name in ("alpha","beta")
key=name.removesuffix("-plain")
blob=(w/'inputs'/(key+'.bin')).read_bytes()
assert h.sha(blob)==cases['hashes'][key]
data=dict(build=build,iso=iso,proof=proof,sha256=h.sha(blob),bytes=len(blob),target=target)
with disk.open('rb') as f:
    _,tree=h.catalog(f)
    clean(tree)
    assert sorted(tree)==orig['files']
vol=h.StoppedDisk(disk,h.library())
try:
    vol.put(target,blob)
finally:vol.close()
def inspect():
    with disk.open('rb') as f:
        gen,tree=h.catalog(f)
        hashes={}
        for path,entry in tree.items():
            if entry[3]==1:
                b=h.read(f,entry)
                row=dict(size=len(b),sha256=h.sha(b))
                if '/InstallGenerations/' in path and len(b)==8:row.update(counter=int.from_bytes(b,'little'))
                hashes[path]=row
        return dict(generation=gen,files=sorted(tree),hashes=hashes)
data['before']=inspect()
h.save(out/'staged.json',data)
from monitor import Stop
import socket
with socket.socket() as reserve:
    reserve.bind(('127.0.0.1',0))
    port=reserve.getsockname()[1]
vm=ui.guest(work/name,disk,media='installed',ready='M7_DESKTOP_READY',ram=512,extra=['-cpu','max,x2apic=off,rdrand=on']+(['-gdb','tcp:127.0.0.1:'+str(port)] if instrument else []))
ui.s.normal_boot(vm)
assert not any('.iso' in s.lower() or 'blkdebug' in s for s in vm.args)
print('Boot',name,flush=True)
try:
    with vm as g:
        g.sock.settimeout(45)
        assert 'M7_DESKTOP_READY build='+build in g.log()
        p=ui.Pointer(g)
        c=desktop.c
        try:
            p.drain()
            c.key(g,'esc')
            desktop.close_all(g,p)
            desktop.launch(g,p,'windows apps',19)
            p.desktop(12012,True)
            p.desktop(54017,True)
            row=files.entries(g)[target]['index']
            for _ in range(128):
                if files.has(g,55000+row):break
                p.desktop(54023,True)
            p.desktop(55000+row,True)
            shot(g,out,'selected')
            marker=len(g.log())
            data['instrumented']=instrument
            if instrument:
                from capture import capture
                at=ui.symbol('pe32_release20',installed=True)[0]
                print('armed at',hex(at),flush=True)
                stop=Stop(g,port,at)
                x,y,width,height,*_=[v for v in files.controls(g) if v[5]==54011][-1]
                scale=ui.integer(g,'scale73',True)
                p.move((x+width//2)*scale//2,(y+height//2)*scale//2);p.drain()
                p.down(True);p.drain()
                p.down(False)
                for i in range(90):
                    if not g.qmp('query-status')['running']:break
                    time.sleep(.1)
                assert not g.qmp('query-status')['running'],g.log()[marker:][-1600:]
                data['halt']=stop.stopped()
                try:
                    print(g.log()[marker:][-1800:],flush=True)
                    data['qmp']=capture(g,ui,at,out,g.log()[marker:])
                finally:stop.release()
            else:
                p.desktop(54011,True,settle=False)
            g.wait('M8_CPL3_CREATED',marker,60)
            until=time.monotonic()+60
            while not re.search('M8_JOB_FAILED|M8_JOB_DONE',g.log()[marker:]):
                if time.monotonic()>until:raise TimeoutError(g.log()[-250:])
                time.sleep(.2)
            p.drain()
            data['worker']=worker_output(g)
            print('output',data['worker'][-900:],flush=True)
            print(g.log()[marker:][-1600:],flush=True)
            shot(g,out,'result')
        except BaseException:
            import traceback; traceback.print_exc()
            raise
finally:
    if vm.serial.exists():(out/'guest.log').write_bytes(vm.serial.read_bytes())
    data['after']=inspect()
    h.save(out/'observation.json',data)
