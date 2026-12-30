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
 if '--stage' in sys.argv:shutil.copyfile(Path(t)/'core/dependentlibs.list',w/'dependentlibs.list')
print('All 36 source hashes verified')
if '--stage' not in sys.argv:sys.exit(0)
a=w.parent/'QA-isofireI-36'
b=w.parent/'MSI-k32pe'
assert not (w/'public').exists()
assert (w/'base.json').read_bytes()==(a/'base.json').read_bytes()
shutil.copyfile(a/'native.json',w/'native.json')
shutil.copytree(a/'assets',w/'assets')
for name in ['WINDOWS8.ELF','esp.bin','kernel.map']:assert sha(w/'assets'/name)==sha(b/name)
p=w/'control.py'
s=p.read_text()
assert s==(a/'control.py').read_text()
s=s.replace("finally:vol.close()", """    extra=(home/'dependentlibs.list').read_bytes()
    assert h.sha(extra)==h.load(home/'reference.json')['items']['core/dependentlibs.list']['sha256']
    vol.put(roots['vriqa']+'/dependentlibs.list',extra)
finally:vol.close()""")
p.write_text(s)
shutil.copyfile(a/'public'/'observation.json',w/'prior.json')
shutil.copyfile(a/'public'/'boot1.log',w/'prior.log')

