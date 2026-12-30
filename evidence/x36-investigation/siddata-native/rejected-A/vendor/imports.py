from pathlib import Path
import tempfile,json,hashlib,subprocess,sys
root=Path(__file__).parent
sys.path.insert(0,str(root))
sys.argv=['uac.py',str(root/'dupfirefox'/'inputs'),'','dupfirefox']
from base import h
for d in root.glob('dup*/result'):
    disk=Path((d/'disk').read_text())
    with disk.open('rb') as f:
        gen,tree=h.catalog(f)
        for path,entry in tree.items():
            if not path.endswith('/UAC.dll'):continue
            blob=h.read(f,entry)
            digest=hashlib.sha256(blob).hexdigest()
            with tempfile.TemporaryDirectory(dir=root) as tmp:
                inp=Path(tmp)/'UAC.dll'
                inp.write_bytes(blob)
                output=subprocess.check_output(['llvm-readobj','--coff-imports','UAC.dll'],cwd=tmp,text=True)
                version=subprocess.check_output(['llvm-readobj','--version'],cwd=tmp,text=True).splitlines()[0]
                text='\n'.join(['Origin: '+path,'SHA-256: '+digest,'Bytes: '+str(len(blob)),version,'llvm-readobj --coff-imports UAC.dll',output])
                (d/'uac-imports.log').write_text(text)
                print(d.parent.name,digest,len(blob))

