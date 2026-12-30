from pathlib import Path
import subprocess,sys,tempfile,hashlib,json,re,shutil
w=Path(__file__).parent
ref=json.loads((w/'reference.json').read_bytes())
def sha(path):
 with path.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def extract(path,names,folder):
 subprocess.run([sys.argv[2],'x','-y',path,*names,'-o'+str(folder)],stdout=subprocess.DEVNULL,check=True)
msi=Path(sys.argv[1])
assert sha(msi)==ref['msi']
names=[k for k in ref['items'] if k.count('/')==1 and (k in ('core/dependentlibs.list','core/firefox.exe') or k.lower().endswith('.dll'))]
assert len(names)==36
with tempfile.TemporaryDirectory(dir=w) as t:
 extract(msi,['Binary.WrappedExe'],t)
 exe=Path(t)/'Binary.WrappedExe'
 assert sha(exe)==ref['stream']
 extract(exe,names,t)
 for k in names:assert sha(Path(t)/k)==ref['items'][k]['sha256']

print('All 36 source hashes verified')
