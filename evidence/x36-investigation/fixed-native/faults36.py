"""Replay each verifier on unmodified evidence and independently damaged temporary copies."""
import hashlib,sys,subprocess,tempfile,shutil
from pathlib import Path
for name in ('baseline','qemu'):
    src=Path(__file__).resolve().parent/name
    if not src.is_dir():
        raise RuntimeError(name)
    for line in (src/'SHA256SUMS').read_text().splitlines():
        digest,path=line.split('  ',1)
        if hashlib.sha256((src/path).read_bytes()).hexdigest()!=digest:
            raise ValueError(path)
    def run(root):
        return subprocess.run([sys.executable,'-B','-X','utf8',str(root/'verify.py')],capture_output=True,text=True,cwd=root)
    ok=run(src)
    if ok.returncode:
        raise RuntimeError(ok.stderr)
    print(name,'original accepted')
    with tempfile.TemporaryDirectory() as work:
        clone=Path(work)/name
        shutil.copytree(src,clone)
        for f in sorted(clone.rglob('*')):
            if f.name not in ('report.bin','guest.log','boot1.log'):continue
            data=f.read_bytes()
            changes=[bytes([data[0]^1])+data[1:]] if f.suffix=='.bin' else [data+b'\nERROR_IO_DEVICE code=1117\n',data+b'\nstatus=0x000000000000045d\n']
            for idx,changed in enumerate(changes):
                f.write_bytes(changed)
                r=run(clone)
                error=r.stderr.splitlines()[-1] if r.stderr else ''
                if not r.returncode or not error.startswith('ValueError:'):
                    raise RuntimeError((f.name,idx,error))
                print(name,f.relative_to(clone).as_posix(),idx,error)
                f.write_bytes(data)

