from pathlib import Path
import tempfile,json,hashlib,subprocess
root=Path(__file__).parent
for d in root.glob('anc*/result'):
    x=json.loads((d/'observation.json').read_text())
    versions={}
    for path,row in x['run']['disk']['hashes'].items():
        if not path.endswith('/System.dll'):continue
        blob=bytes.fromhex(row['hex'])
        digest=hashlib.sha256(blob).hexdigest()
        if digest!=row['sha256'] or len(blob)!=row['size']:raise ValueError('raw capture mismatch')
        with tempfile.TemporaryDirectory(dir=root) as tmp:
            inp=Path(tmp)/'System.dll'
            inp.write_bytes(blob)
            output=subprocess.check_output(['llvm-readobj','--coff-imports','System.dll'],cwd=tmp,text=True)
            version=subprocess.check_output(['llvm-readobj','--version'],cwd=tmp,text=True).splitlines()[0]
            text='\n'.join(['Origin: '+path,'SHA-256: '+digest,'Bytes: '+str(len(blob)),version,'llvm-readobj --coff-imports System.dll',output])
            (d/'system-imports.log').write_text(text)
            print(d.parent.name,digest,len(blob))

