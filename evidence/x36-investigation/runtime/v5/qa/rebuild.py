from pathlib import Path
import tempfile,sys,hashlib,subprocess,shutil,json
if not __debug__:raise RuntimeError('No -O')
w=Path(__file__).resolve().parent
src=Path(sys.argv[1]).resolve();lib=Path(sys.argv[2]).resolve()
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
dest=w/'rebuild'
dest.mkdir(exist_ok=True)
files=['build.py','reader.c','access.inc']
for f in files:shutil.copyfile(src/f,dest/f)
subprocess.run([sys.executable,'-B',dest/'build.py',lib],check=True)
exe=dest/'reader.exe'
expected=json.loads((w/'fixtures.json').read_bytes())['reader']['files']['reader.exe']
assert sha(exe)==expected=='a1e1f0afe84dde020cca92dfd2e972f3e882478a470892e6ee9ab5f312d0556b'
hashes={f:sha(dest/f) for f in files}
result=dict(sha256=sha(exe),bytes=exe.stat().st_size,sources=hashes,libx86emu=subprocess.check_output(['git','rev-parse','HEAD'],cwd=lib,text=True).strip())
print(result)
if (w/'worker.json').exists():assert json.loads((w/'worker.json').read_bytes())==result
else:(w/'worker.json').write_text(json.dumps(result,indent=2)+'\n')




