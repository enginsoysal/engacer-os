from pathlib import Path
import tempfile,hashlib,subprocess,re,sys,json
w=Path(__file__).parent
ref=json.loads((w/'reference.json').read_bytes())
def sha(path):
 with path.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def extract(path,names,folder):
 subprocess.run([sys.argv[2],'x','-y',path,*names,'-o'+str(folder)],stdout=subprocess.DEVNULL,check=True)
msi=Path(sys.argv[1])
assert sha(msi)==ref['msi']
with tempfile.TemporaryDirectory(dir=w) as t:
 extract(msi,['Binary.WrappedExe'],t)
 exe=Path(t)/'Binary.WrappedExe'
 assert sha(exe)==ref['stream']
 extract(exe,['core/nss3.dll'],t)
 k='core/nss3.dll'
 assert sha(Path(t)/k)==ref['items'][k]['sha256']
 s=subprocess.check_output(['llvm-readobj','--coff-imports',Path(t)/k],text=True)
 for name,blk in re.findall(r'Name: (\S+)\n([^}]+)',s):

    if name.upper()=='WSOCK32.DLL':
        numbers=list(map(int,re.findall(r'Symbol:  \((\d+)\)',blk)))
        print(numbers)
        entry=dict(name=name,ordinals=numbers,sha256=ref['items'][k]['sha256'])
        out=w/'nss.json'
        if out.exists():assert json.loads(out.read_bytes())==entry
        else:out.write_text(json.dumps(entry))
        break
 else:raise ValueError('missing import descriptor')
