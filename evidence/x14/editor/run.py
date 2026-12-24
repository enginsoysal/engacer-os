from driver import *
from pathlib import Path
from original_window_trace4 import views,wait_for
from original_menu145_run import commands
from update261210_qemu import mapped_fingerprint
assert __debug__
if len(sys.argv)<3:raise ValueError('usage: run.py BASE NAME [--reuse PATH]')
base=Path(sys.argv[1]).resolve()
out=w/sys.argv[2]
orig=pin(base)
out.mkdir()
desktop.c.OUT=out
doc='/Users/Owner/Documents'
if '--reuse' in sys.argv:
    last=w/sys.argv[sys.argv.index('--reuse')+1]
    fixture=load(last/'fixture.json')
    exe=fixture['exe']
    disk_orig=Path((last/'disk').read_text())
else:
    exe='editor.exe'
    src=w/'editor-static.exe'
    fixture=fixtures.package(out,'TextEditor',fixtures.guid(),{exe:src})
    fixture.update(mapped_fnv32=mapped_fingerprint(src.read_bytes()))
    fixture.update(exe=exe,prefix='test'+secrets.token_hex(4),addition='add'+secrets.token_hex(4))
    disk_orig=disk(base)
A=apps+fixture['guid']
before=fixture['prefix'].encode()
after=before+fixture['addition'].encode()
save(out/'fixture.json',fixture)
work,clone,proof=copy_sparse(disk_orig,'editor14')
assert proof['clone_sha256']==proof['source_sha256'] and disk_orig.resolve()!=clone.resolve()
save(out/'source.json',dict(pin=PIN,proof=proof))
(out/'disk').write_text(str(clone))
if '--reuse' not in sys.argv:
    assert proof['clone_sha256']==orig['disk']
    with clone.open('rb') as f:
        tree=catalog(f)[1]
        assert not any(k.startswith(apps) for k in tree)
    vol=StoppedDisk(clone,library())
    try:
        for path,blob in [(down+'/TextEditor.msi',(out/'TextEditor.msi').read_bytes()),(doc+'/sample.txt',before)]:
            assert path not in tree
            vol.put(path,blob)
    finally:vol.close()
    with boot(work,clone,out,'normal') as (g,p):
        print('install',flush=True)
        result=install(g,p,'TextEditor')
        (out/'install.txt').write_text(result,encoding='utf8')
        assert A+'/product.bin' in files.entries(g)
        shot(g,out,'installed')
    print('installed',flush=True)
with clone.open('rb') as f:
    tree=catalog(f)[1]
    assert sha(read(f,tree[A+'/'+exe]))==fixture['files'][exe]
    assert read(f,tree[doc+'/sample.txt'])==before
def console(g):
    raw=ui.memory(g,ui.symbol('info8',installed=True)[0],496+16384)
    state,_,code=struct.unpack_from('<III',raw)
    return state,code,raw[496:].split(b'\0')[0].decode(errors='replace')
def launch(g,p):
    choose_product(g,p,A,[A])
    p.desktop(12301,True)
    choose_file(g,p,A+'/'+exe)
    at=len(g.log())
    p.desktop(54011,True,settle=False)
    g.wait('M8_CPL3_CREATED',at,60)
    p.drain()
    print('started',flush=True)
    return at
exec((w/'editor_test.py').read_text(encoding="utf-8"))

