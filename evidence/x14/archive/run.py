"""X14B. Drive original 7-Zip GUI with anonymous random ZIP inputs."""
from driver import *
from x10_msi_reference import SEVEN, SEVEN_SHA, reference
from extract261214_qemu import A,MSI,DOCS,click_label,dialog_button,views,commands,select,wait_for,output
from x10_disk import verify_payload
import random,time,io,zipfile,secrets
assert __debug__
base=Path(sys.argv[1]).resolve()
out=w/sys.argv[2]
orig=pin(base)
out.mkdir()
desktop.c.OUT=out
ref=reference(SEVEN,SEVEN_SHA)
assert ref['root']==A
save(out/'original.json',ref)
seed=int(sys.argv[3]) if len(sys.argv)>3 else secrets.randbits(64)
rng=random.Random(seed)
modes=['store','deflate','crc','broken']
inputs={}
for i,mode in enumerate(modes):
    label=mode+'-'+rng.randbytes(4).hex()
    source=io.BytesIO()
    with zipfile.ZipFile(source,'w',compression=zipfile.ZIP_STORED if not i else zipfile.ZIP_DEFLATED) as z:
        for name,data in [('readme.txt',(label+' '+rng.randbytes(21).hex()+'\r\n').encode()*53),('block.bin',rng.randbytes(19169)),('folder/value.dat',rng.randbytes(71)),('folder/same.txt',rng.randbytes(159)),('same.txt',rng.randbytes(823))]:
            item=zipfile.ZipInfo(name,(2026,1,1,0,0,0));item.create_system=0;item.external_attr=0x20
            z.writestr(item,data,compress_type=z.compression)
    blob=source.getvalue()
    if mode=='crc':
        # Flip a payload byte, keeping both ZIP directory records and CRC intact.
        original=(out/inputs['store']).read_bytes()
        blob=original[:51]+bytes([original[51]^64])+original[52:]
    if mode=='broken':blob=blob[:10]
    leaf=label+'.zip'
    inputs[mode]=leaf
    (out/leaf).write_bytes(blob)
save(out/'cases.json',dict(seed=seed,inputs=inputs,pin=PIN,msi_sha256=SEVEN_SHA))
work,clone,proof=copy_sparse(disk(base),'x14b')
assert proof['clone_sha256']==proof['source_sha256']==orig['disk'] and disk(base).resolve()!=clone.resolve()
save(out/'source.json',dict(pin=PIN,proof=proof))
(out/'disk').write_text(str(clone))
with clone.open('rb') as f:
    tree=catalog(f)[1]
    assert not any(k.startswith(apps) for k in tree) and down+'/'+MSI not in tree
vol=StoppedDisk(clone,library())
try:vol.put(down+'/'+MSI,SEVEN.read_bytes())
finally:vol.close()
with boot(work,clone,out,'install') as (g,p):
    result=install(g,p,MSI[:-4])
    (out/'installer.txt').write_text(result,encoding='utf8')
    assert A+'/product.bin' in files.entries(g)
with clone.open('rb') as f:
    tree=catalog(f)[1]
    verify_payload(f,tree,ref)
    observed={}
    for path in ref['files']:
        data=read(f,tree[A+'/'+path])
        observed[path]={'size':len(data),'sha256':sha(data)}
    save(out/'installed.json',observed)
    assert sha(read(f,tree[down+'/'+MSI]))==SEVEN_SHA
vol=StoppedDisk(clone,library())
try:
    for leaf in inputs.values():
        assert DOCS+'/'+leaf not in tree
        vol.put(DOCS+'/'+leaf,(out/leaf).read_bytes())
finally:vol.close()
print('Installed and staged',flush=True)
exec((w/'trial.py').read_text(encoding='utf8'))

