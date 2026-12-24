from driver import *
from pathlib import Path
assert __debug__
if len(sys.argv)<3:raise ValueError('usage: run.py BASE NAME [--baseline] [--inputs DIR]')
base=Path(sys.argv[1]).resolve()
out=w/sys.argv[2]
orig=pin(base)
out.mkdir()
desktop.c.OUT=out
if '--inputs' in sys.argv:
    import shutil
    src=Path(sys.argv[sys.argv.index('--inputs')+1]).resolve()
    shutil.copytree(src,out/'inputs')
    data=load(out/'inputs/fixtures.json')
else:
    data=fixtures.make(out/'inputs')
A,B,G=[apps+data[k]['guid'] for k in ('alpha','beta','gamma')]
C=A+'/Dependencies/'+data['gamma']['guid']
leaf=data['name']
R='/.Engacer/DependencyRequest.bin'
vals=data['values']
work,clone,proof=copy_sparse(disk(base),'qa13')
assert proof['clone_sha256']==proof['source_sha256']==orig['disk'] and disk(base).resolve()!=clone.resolve()
save(out/'source.json',dict(pin=PIN,proof=proof))
(out/'disk').write_text(str(clone))
with clone.open('rb') as f:
    tree=catalog(f)[1]
    assert not any(k.startswith(apps) for k in tree)
vol=StoppedDisk(clone,library())
try:
    for label in ('alpha','beta','gamma'):
        path=down+'/'+label+'.msi'
        assert path not in tree
        blob=(out/'inputs'/(label+'.msi')).read_bytes()
        assert sha(blob)==data[label]['msi']
        vol.put(path,blob)
finally:vol.close()
with boot(work,clone,out,'normal') as (g,p):
    for label in ('alpha','beta'):
        print('install',label,flush=True)
        result=install(g,p,label)
        (out/(label+'.txt')).write_text(result,encoding='utf8')
        assert apps+data[label]['guid']+'/product.bin' in files.entries(g)
        shot(g,out,label)
print('standalone installed',flush=True)
exec((w/'trial.py').read_text())

