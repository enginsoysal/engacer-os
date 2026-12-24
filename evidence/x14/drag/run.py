from driver import *
from helper261204_baseline_qemu import MSI,A
from extract261214_qemu import archive,DOCS
import secrets,zipfile
from update261210_qemu import mapped_fingerprint
if len(sys.argv) not in (3,4):raise ValueError("run.py BASE OUT [INPUT_DIR]")
base=Path(sys.argv[1]).resolve()
out=w/sys.argv[2]
orig=pin(base)
out.mkdir()
desktop.c.OUT=out
work,clone,proof=copy_sparse(disk(base),'drag14')
assert proof['clone_sha256']==proof['source_sha256']==orig['disk'] and disk(base).resolve()!=clone.resolve()
save(out/'source.json',dict(pin=PIN,proof=proof))
(out/'disk').write_text(str(clone))
with clone.open('rb') as f:
    tree=catalog(f)[1]
    assert not any(k.startswith(apps) for k in tree) and MSI not in tree
blob=Path('third_party/7zip/7z2606-x64.msi').read_bytes()
assert sha(blob)=='6dc822569e777d9a3ecd5ffcbc22b55600af87e6c5d9810a64e8566cf5a4af9f'
token=secrets.token_hex(4)
inputs={name:secrets.token_bytes(n) for name,n in [('plain-'+token+'.txt',14277),('arch-'+token+'.txt',15125)]}
plain,inner=inputs
zname='demo-'+token+'.zip'
zdata=archive({inner:inputs[inner]})
if len(sys.argv)==4:
    directory=Path(sys.argv[3])
    recorded=load(directory/'inputs.json')
    plain,inner,zname=(recorded[k] for k in ('plain','inner','zip'))
    zdata=(directory/zname).read_bytes()
    with zipfile.ZipFile(directory/zname) as z:
        assert z.namelist()==[inner]
        inputs={plain:(directory/plain).read_bytes(),inner:z.read(inner)}
    assert recorded['hashes']=={k:sha(v) for k,v in inputs.items()}
(out/zname).write_bytes(zdata)
(out/plain).write_bytes(inputs[plain])
save(out/'inputs.json',dict(msi=sha(blob),plain=plain,inner=inner,zip=zname,hashes={k:sha(v) for k,v in inputs.items()}))
vol=StoppedDisk(clone,library())
try:
    vol.put(MSI,blob)
    vol.put(DOCS+'/'+plain,inputs[plain])
    vol.put(DOCS+'/'+zname,zdata)
finally:vol.close()
with boot(work,clone,out,'normal') as (g,p):
    print('install',MSI,flush=True)
    (out/'installer.txt').write_text(install(g,p,'7z2606-x64'),encoding='utf8')
    assert A+'/product.bin' in files.entries(g)
prior=load(Path("evidence/2612/13/release-acceptance.json"))['payload_sha256']
with clone.open('rb') as f:
    tree=catalog(f)[1]
    hashes={k:sha(read(f,tree[k])) for k in (MSI,A+'/7zFM.exe',A+'/7z.dll')}
    assert hashes[MSI]==sha(blob)
    assert all(v==prior[k] for k,v in hashes.items() if k!=MSI)
    save(out/'mapped.json',{k:mapped_fingerprint(read(f,tree[k])) for k in hashes if k!=MSI})
save(out/'installed.json',dict(pin=PIN,disk=digest(clone),hashes=hashes))
print('Installed',flush=True)
