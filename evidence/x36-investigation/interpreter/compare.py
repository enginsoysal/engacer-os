"""Cross-check raw reader reports and QA source hashes. Not a QEMU runner."""
from pathlib import Path
import struct,hashlib,json,sys,subprocess
root=Path(__file__).resolve().parent
def check(ok,what):
    if not ok: raise ValueError(what)
iso='094d2827d9e2c3f53cf40e832f94bcda8201a1a128ca66b000d889f9e82e5928'
hashes=set()
for v,d in enumerate([root,root/'modules',root/'synchronization',root/'conversion'],1):
    q=d/'qa'
    check(json.loads((q/'pin.json').read_bytes())['iso']==iso,'ISO')
    work=json.loads((q/'worker.json').read_bytes())
    hashes.add(work['sha256'])
    for f,sha in work['sources'].items():
        check(hashlib.sha256((d/f).read_bytes()).hexdigest()==sha,f)
    for line in (q/'SHA256SUMS').read_text().splitlines():
        sha,name=line.split('  ',1)
        check(hashlib.sha256((q/name).read_bytes()).hexdigest()==sha,name)
    subprocess.run([sys.executable,'-B',q/'verify.py'],check=True,stdout=subprocess.DEVNULL)
    for p in sorted(q.glob('*/report.bin')):
        data=p.read_bytes()
        check(len(data)==[0,288,556,580,588][v],p)
        n,stop,steps,r,w,size,span,entry=struct.unpack_from('<8I',data)
        check(n==v and steps>0 and r>0 and w>0,p)
        fields=[data[i:i+128] for i in range(32,288 if v==1 else 544,128)]
        if v==4:check(all(b'\0' in f and not any(f.split(b'\0',1)[1]) for f in fields),p)
        if p.parent.name=='valid':
            check((size,span,entry)==(95785328,286720,216992),p)
        print(v,p.parent.name,'stop',stop,'steps',steps,[f.split(b'\0',1)[0].decode('ascii') for f in fields],list(struct.iter_unpack('<I',data[544:])))
check(len(hashes)==4,'distinct builds')
