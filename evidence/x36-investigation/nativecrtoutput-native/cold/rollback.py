from pathlib import Path
import os,json,time,re,inspect as inspectmod,hashlib,sys
w=Path(__file__).parent.resolve()
os.environ['QA36_MAP']=str(w/'kernel.map')
from base import *
from helper261204_baseline_qemu import files,worker_output,front,choose_file
assert __debug__
fn=inspectmod.getclosurevars(ui.symbol.__wrapped__).nonlocals['base']
fn.__globals__['MAPS74']={k:(w/'kernel.map').read_text() for k in (True,False)}
ui.symbol.cache_clear()
build='f942fddd4d9f351c1d1e4cfb4c576be1'
ref=h.load(w/'reference.json')
src=w.parent/'MSI-nativecrt'/'first'
for i in range(1200):
 if (src/'guest.log').is_file() and (src/'observation.json').is_file() and 'after' in h.load(src/'observation.json'):break
 time.sleep(2)
else:raise TimeoutError('No confirmed stopped guest')
source=Path((src/'disk').read_text()).resolve()
assert source.name=='owned.img' and source.is_relative_to((src.parent/'scratch').resolve())
assert source.stat().st_size==4*1024**3
first=h.load(src/'observation.json')
assert first['build']==build and first['sha256']==ref['msi']
print('source stopped',first['after']['generation'],flush=True)
def inventory(path):
 with path.open('rb') as f:
    gen,tree=h.catalog(f)
    files={}
    for path,entry in tree.items():
        if entry[3]==1:
            b=h.read(f,entry)
            files[path]=dict(sha256=h.sha(b),size=len(b))
    return dict(generation=gen,files=sorted(tree),hashes=files)
orig=inventory(source)
assert orig['generation']==first['after']['generation'] and orig['files']==first['after']['files']
assert all(all(first['after']['hashes'][n][k]==v for k,v in obj.items()) for n,obj in orig['hashes'].items())
h.save(w/'original.json',orig)
paths=[n for n in orig['files'] if n.lower().endswith('/mozilla firefox/firefox.exe')]
print('firefox candidates',paths,flush=True)
assert not paths
path=None
def absent(row):
    assert not any(n.lower().endswith(('/firefox.exe','/xul.dll','/product.bin')) or n.lower().startswith('/applications/windows/') for n in row['files'])
    assert row['hashes'][first['target']]['sha256']==ref['msi']
absent(orig)
work,disk,proof=h.copy_sparse(source,'x367browser')
assert disk.resolve().is_relative_to((w/'scratch').resolve()) and disk.resolve()!=source
assert proof['source_sha256']==proof['clone_sha256'] and inventory(disk)==orig
(w/'disk').write_text(str(disk))
print('clone',proof,flush=True)
out=w/'result'
out.mkdir()
desktop.c.OUT=out
trace=w/'cpu-local-only.log'
vm=ui.guest(work/'cold',disk,media='installed',ready='M7_DESKTOP_READY',ram=512,extra=['-cpu','max,x2apic=off,rdrand=on','-d','cpu','-dfilter',hex(ref['entry'])+'+1','-D',str(trace)])
ui.s.normal_boot(vm)
assert not any('.iso' in s.lower() or 'blkdebug' in s.lower() for s in vm.args)
data=dict(build=build,source='f82e7e99038c4aca87a39e47084327338891e113',path=path,proof=proof,args=[str(s).replace(str(w),'<QA>').replace(str(Path.home()),'<HOME>') for s in vm.args],events=[])
def save():
 h.save(out/'observation.json',data)
def snap(tag):
 time.sleep(.25)
 shot(g,out,tag)
 row=dict(name=tag,app=files.app(g),buttons=[c[5] for c in files.controls(g) if 12000<=c[5]<12400 or 54000<=c[5]<68000])
 data['events'].append(row)
 print(row,flush=True);save()
def pick(target):
 row=files.entries(g)[target]['index']
 for j in range(20):
    shown=[c[5] for c in files.controls(g)]
    if 55000+row in shown:
        p.desktop(55000+row,True)
        return
    if 54023 not in shown:break
    p.desktop(54023,True)
 raise AssertionError('not visible '+target)
save()
try:
 with vm as g:
    g.sock.settimeout(120)
    assert 'M7_DESKTOP_READY build='+build in g.log()
    p=ui.Pointer(g)
    p.drain()
    print('desktop ready',flush=True)
    shot(g,out,'desktop')
    g.qmp('stop')
    try:data['cold']=inventory(disk)
    finally:g.qmp('cont')
    save()
    absent(data['cold'])
    front(g,p)
    p.desktop(12208,True)
    snap('products')
    assert not any(12200<=k<=12207 or k==12301 for k in data['events'][-1]['buttons'])
    assert not any(n.lower().endswith('/firefox.exe') for n in files.entries(g))
    print('No registered Windows application',flush=True)
finally:
 if vm.serial.is_file():(out/'guest.log').write_bytes(vm.serial.read_bytes())
 data['after']=inventory(disk)
 data['source_still_identical']=h.digest(source)==proof['source_sha256']
 save()


absent(data['after'])

